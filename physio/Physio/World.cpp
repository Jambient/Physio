#include "World.h"
#include <stdexcept>
#include <algorithm>
#include <unordered_set>
#include <concurrent_vector.h>
#include "Profiler.h"
#include "GlobalSettings.h"

struct
{
	bool operator() (const EntityIndexPair& a, const EntityIndexPair& b) const { return a.second < b.second; }
}
entityPairLess;

struct PairHash {
	std::size_t operator()(const std::pair<Entity, Entity>& p) const noexcept {
		// Order-independent hash
		// XOR the ids after sorting them
		Entity a = std::min(p.first, p.second);
		Entity b = std::max(p.first, p.second);
		return (std::hash<Entity>()(a) * 73856093u) ^ (std::hash<Entity>()(b) * 19349663u);
	}
};



World::World() : threadPool(10)
{
	for (Entity index = 0; index < MAX_OBJECTS; index++)
	{
		availableIndexes.push(index);
	}
	activeEntities.reserve(MAX_OBJECTS);

	Vec3 minPos = Vec3(minX, 0.0f, minZ);
	Vec3 maxPos = Vec3(maxX, 50.0f, maxZ);
	grid = new UniformGrid(minPos, maxPos, 4.0f);

	entityPairs.reserve(activeEntities.size());
	cellRanges.reserve(entityPairs.size() / 2);
}

World::~World()
{
	delete grid;
}

Entity World::CreateEntity(const Vec3& position, const Vec3& size, const Vec3& velocity, const Vec3& color, GeometryType geometry)
{
	if (availableIndexes.empty())
	{
		throw std::runtime_error("Unable to create any more entities");
	}

	Entity entity = availableIndexes.front();
	availableIndexes.pop();

	positions[entity] = position;
	sizes[entity] = size;
	velocities[entity] = velocity;
	colors[entity] = color;
	geometries[entity] = geometry;

	activeEntities.push_back(entity);

	return entity;
}

inline bool World::CheckCollision(Entity e1, Entity e2) noexcept
{
	Vec3 d = positions[e1] - positions[e2];
	float r = 0.5f * (sizes[e1].x + sizes[e2].x);
	return Vec3::Dot(d, d) < r * r;
}

void World::ResolveCollision(Entity e1, Entity e2)
{
	Vec3 normal = (positions[e1] - positions[e2]).normalized();
	Vec3 relativeVelocity = velocities[e1] - velocities[e2];

	// Compute the relative velocity along the normal
	float impulse = Vec3::Dot(relativeVelocity, normal);

	// Ignore collision if objects are moving away from each other
	if (impulse > 0.0f) {
		return;
	}

	// Compute the collision impulse scalar
	float e = 0.1f; // Coefficient of restitution (0 = inelastic, 1 = elastic)
	float dampening = 0.9f; // Dampening factor (0.9 = 10% energy reduction)
	float j = -(1.0f + e) * impulse * dampening;

	velocities[e1] += normal * j;
	velocities[e2] -= normal * j;
}

void World::BuildGrid()
{
	PROFILE_START("Process Chunks");

	entityPairs.clear();
	cellRanges.clear();

	const size_t numThreads = std::max(1u, std::thread::hardware_concurrency());
	std::vector<std::vector<EntityIndexPair>> threadPairs(numThreads);

	const size_t chunkSize = (activeEntities.size() + numThreads - 1) / numThreads;

	auto processChunk = [&](size_t start, size_t end, size_t threadIndex)
		{
			auto& localPairs = threadPairs[threadIndex];
			localPairs.reserve((end - start) * 8);

			for (size_t i = start; i < end; ++i)
			{
				Entity object = activeEntities[i];
				const Vec3& position = positions[object];
				const Vec3& halfSize = sizes[object] * 0.5f;

				const IVec3 minCell = grid->WorldToCell(position - halfSize);
				const IVec3 maxCell = grid->WorldToCell(position + halfSize);

				for (int x = minCell.x; x <= maxCell.x; ++x)
				{
					for (int y = minCell.y; y <= maxCell.y; ++y)
					{
						for (int z = minCell.z; z <= maxCell.z; ++z)
						{
							IVec3 cellPos(x, y, z);
							if (!grid->InBounds(cellPos))
								continue;

							size_t cellID = grid->CellToID(cellPos);
							localPairs.push_back({ object, cellID });
						}
					}
				}
			}
		};

	// start threads
	std::vector<std::thread> threads;
	threads.reserve(numThreads);

	for (size_t t = 0; t < numThreads; t++)
	{
		size_t start = t * chunkSize;
		size_t end = std::min(start + chunkSize, activeEntities.size());
		if (start >= end) break;

		threads.emplace_back(processChunk, start, end, t);
	}

	for (auto& thread : threads)
		thread.join();

	// merge all thread results
	size_t totalPairs = 0;
	for (auto& vec : threadPairs)
		totalPairs += vec.size();
	entityPairs.reserve(totalPairs);

	for (auto& vec : threadPairs)
		entityPairs.insert(entityPairs.end(),
			std::make_move_iterator(vec.begin()),
			std::make_move_iterator(vec.end()));

	PROFILE_END(); // Process Chunks

	if (entityPairs.empty()) return;

	PROFILE_START("Sort Pairs");

	std::sort(entityPairs.begin(), entityPairs.end(), entityPairLess);

	size_t startIndex = 0;
	size_t currentCell = entityPairs[0].second;

	for (size_t i = 1; i <= entityPairs.size(); i++)
	{
		if (i == entityPairs.size() || entityPairs[i].second != currentCell)
		{
			CellRange range;
			range.startIndex = startIndex;
			range.count = i - startIndex;
			cellRanges.push_back(range);

			if (i < entityPairs.size())
			{
				startIndex = i;
				currentCell = entityPairs[i].second;
			}
		}
	}

	PROFILE_END(); // Sort Pairs
}

void World::Update(float deltaTime)
{
	grid->SetCellSize(GlobalSettings::PhysicsGridSize);

	const float floorY = 0.0f;
	const float dampening = 0.7f;

	PROFILE_START("Integrate Entities");

	for (Entity object : activeEntities)
	{
		velocities[object].y += gravity * deltaTime;
		positions[object] += velocities[object] * deltaTime;

		if (positions[object].y - sizes[object].y / 2.0f < floorY)
		{
			positions[object].y = floorY + sizes[object].y / 2.0f;
			velocities[object].y = -velocities[object].y * dampening;
		}

		Vec3 halfSize = sizes[object] * 0.5f;
		float minXBound = minX + halfSize.x;
		float maxXBound = maxX - halfSize.x;
		if (positions[object].x < minXBound)
		{
			positions[object].x = minXBound;
			velocities[object].x = -velocities[object].x * dampening;
		}
		else if (positions[object].x > maxXBound)
		{
			positions[object].x = maxXBound;
			velocities[object].x = -velocities[object].x * dampening;
		}

		float minZBound = minZ + halfSize.z;
		float maxZBound = maxZ - halfSize.z;
		if (positions[object].z < minZBound)
		{
			positions[object].z = minZBound;
			velocities[object].z = -velocities[object].z * dampening;
		}
		else if (positions[object].z > maxZBound)
		{
			positions[object].z = maxZBound;
			velocities[object].z = -velocities[object].z * dampening;
		}
	}

	PROFILE_END(); // Intergrate Entities

	PROFILE_START("Build Grid");
	BuildGrid();
	PROFILE_END(); // Build Grid

	PROFILE_START("Build Collisions");

	const size_t numThreads = std::max(1u, std::thread::hardware_concurrency());
	std::vector<std::vector<std::pair<Entity, Entity>>> threadCollisions(numThreads);
	std::vector<std::thread> threads;

	const size_t chunkSize = (cellRanges.size() + numThreads - 1) / numThreads;

	auto processRangeChunk = [&](size_t start, size_t end, size_t threadIndex)
		{
			auto& local = threadCollisions[threadIndex];
			local.reserve((end - start) * 8);

			for (size_t c = start; c < end; ++c)
			{
				const CellRange& range = cellRanges[c];
				const size_t begin = range.startIndex;
				const size_t rangeEnd = begin + range.count;

				// cell has to have more than 1 object for a collision to occur
				if (range.count <= 1)
					continue;

				for (size_t i = begin; i < rangeEnd - 1; ++i)
				{
					const Entity e1 = entityPairs[i].first;
					for (size_t j = i + 1; j < rangeEnd; ++j)
					{
						const Entity e2 = entityPairs[j].first;
						if (CheckCollision(e1, e2))
							local.emplace_back(e1, e2);
					}
				}
			}
		};

	// start threads
	threads.reserve(numThreads);
	for (size_t t = 0; t < numThreads; ++t)
	{
		const size_t start = t * chunkSize;
		const size_t end = std::min(start + chunkSize, cellRanges.size());
		if (start >= end) break;
		threads.emplace_back(processRangeChunk, start, end, t);
	}

	for (auto& thread : threads)
		thread.join();

	// Merge
	size_t total = 0;
	for (auto& v : threadCollisions) total += v.size();
	std::vector<std::pair<Entity, Entity>> collisions;
	collisions.reserve(total);
	for (auto& v : threadCollisions)
		collisions.insert(collisions.end(),
			std::make_move_iterator(v.begin()),
			std::make_move_iterator(v.end()));

	PROFILE_END(); // Build Collisions (Fast)

	PROFILE_START("Iterate Velocities");

	for (uint8_t i = 0; i < GlobalSettings::PhysicsVelocityIterations; ++i)
	{
		for (auto& collision : collisions)
		{
			Entity e1 = collision.first;
			Entity e2 = collision.second;

			Vec3 normal = (positions[e1] - positions[e2]).normalized();
			Vec3 relativeVelocity = velocities[e1] - velocities[e2];

			// Compute the relative velocity along the normal
			float impulse = Vec3::Dot(relativeVelocity, normal);

			// Ignore collision if objects are moving away from each other
			if (impulse > 0.0f) {
				continue;
			}

			// Compute the collision impulse scalar
			float e = 0.1f; // Coefficient of restitution (0 = inelastic, 1 = elastic)
			float dampening = 0.9f; // Dampening factor (0.9 = 10% energy reduction)
			float j = -(1.0f + e) * impulse * dampening;

			velocities[e1] += normal * j;
			velocities[e2] -= normal * j;
		}
	}

	PROFILE_END(); // Iterate Velocities

	PROFILE_START("Iterate Positions");

	for (uint8_t i = 0; i < GlobalSettings::PhysicsPositionIterations; ++i)
	{
		for (auto& collision : collisions)
		{
			Entity e1 = collision.first;
			Entity e2 = collision.second;

			Vec3 distance = positions[e1] - positions[e2];
			Vec3 normal = distance.normalized();
			float penetration = (sizes[e1].x * 0.5f + sizes[e2].x * 0.5f) - distance.magnitude();

			float newPenetration = (penetration - 0.01f) > 0.0f ? (penetration - 0.01f) : 0.0f;
			Vec3 correction = normal * (newPenetration * GlobalSettings::PhysicsPositionCorrection / 2.0f);

			positions[e1] += correction * 0.5f;
			positions[e2] -= correction * 0.5f;
		}
	}

	PROFILE_END(); // Iterate Positions
}
