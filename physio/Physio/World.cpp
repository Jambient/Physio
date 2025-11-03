#include "World.h"
#include <stdexcept>
#include <algorithm>
#include <unordered_set>
#include <concurrent_vector.h>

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



World::World()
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

bool World::CheckCollision(Entity e1, Entity e2)
{
	return (positions[e1] - positions[e2]).magnitude() < sizes[e1].x * 0.5f + sizes[e2].x * 0.5f;
	/*return (std::abs(positions[e1].x - positions[e2].x) * 2 < (sizes[e1].x + sizes[e2].x)) &&
		(std::abs(positions[e1].y - positions[e2].y) * 2 < (sizes[e1].y + sizes[e2].y)) &&
		(std::abs(positions[e1].z - positions[e2].z) * 2 < (sizes[e1].z + sizes[e2].z));*/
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
	entityPairs.clear();
	cellRanges.clear();

	auto processChunk = [&](size_t start, size_t end)
		{
			std::vector<EntityIndexPair> localPairs;

			for (size_t i = start; i < end; i++)
			{
				Entity object = activeEntities[i];

				Vec3 halfSize = sizes[object] * 0.5f;
				Vec3 minCorner = positions[object] - halfSize;
				Vec3 maxCorner = positions[object] + halfSize;
				Vec3 corners[8] = {
					{ minCorner.x, minCorner.y, minCorner.z },
					{ maxCorner.x, minCorner.y, minCorner.z },
					{ minCorner.x, maxCorner.y, minCorner.z },
					{ maxCorner.x, maxCorner.y, minCorner.z },
					{ minCorner.x, minCorner.y, maxCorner.z },
					{ maxCorner.x, minCorner.y, maxCorner.z },
					{ minCorner.x, maxCorner.y, maxCorner.z },
					{ maxCorner.x, maxCorner.y, maxCorner.z },
				};

				std::unordered_set<size_t> uniqueCells;
				uniqueCells.reserve(8);

				for (const Vec3& corner : corners)
				{
					IVec3 cellPos = grid->WorldToCell(corner);
					if (!grid->InBounds(cellPos))
						continue;

					size_t gridIndex = grid->CellToID(cellPos);
					uniqueCells.insert(gridIndex);
				}

				for (size_t cellID : uniqueCells)
				{
					localPairs.push_back({ object, cellID });
				}
			}

			std::lock_guard<std::mutex> lock(entityPairsMutex);
			entityPairs.insert(entityPairs.end(), localPairs.begin(), localPairs.end());
		};

	size_t numThreads = 2;//std::thread::hardware_concurrency();
	std::vector<std::thread> threads;
	size_t chunkSize = (activeEntities.size() + numThreads - 1) / numThreads;

	for (size_t t = 0; t < numThreads; t++) {
		size_t start = t * chunkSize;
		size_t end = std::min(start + chunkSize, activeEntities.size());
		if (start >= end) break;  // in case there are fewer entities than threads
		threads.emplace_back(processChunk, start, end);
	}

	for (auto& thread : threads) {
		thread.join();
	}

	if (entityPairs.empty()) return;

	std::sort(entityPairs.begin(), entityPairs.end(), entityPairLess);

	size_t startIndex = 0;
	size_t currentCell = entityPairs[0].second;

	for (size_t i = 1; i <= entityPairs.size(); i++)
	{
		if (i == entityPairs.size() || entityPairs[i].second != currentCell)
		{
			CellRange range;
			//range.cellIndex = currentCell;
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

	/*for (Entity object = 0; object < MAX_OBJECTS; object++) 
	{
		Vec3 cellPos = grid->WorldToCell(positions[object]);
		if (!grid->InBounds(cellPos)) continue;

		size_t gridIndex = grid->CellToID(cellPos);

		grid->bins[gridIndex].push_back(object);
	}

	for (size_t index = 0; index < grid->bins.size(); index++)
	{
		if (!grid->bins[index].empty())
		{
			grid->activeCells.push_back(index);
		}
	}*/
}

void World::Update(float deltaTime)
{
	const float floorY = 0.0f;
	const float dampening = 0.7f;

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

	BuildGrid();

	/*std::unordered_set<std::pair<Entity, Entity>, PairHash> processedPairs;
	processedPairs.reserve(activeEntities.size() * 2);*/

	size_t numThreads = 1;//std::thread::hardware_concurrency();
	std::vector<std::vector<std::pair<Entity, Entity>>> threadCollisions(numThreads);
	std::vector<std::thread> threads;

	auto processRangeChunk = [&](size_t start, size_t end, size_t threadIndex)
		{
			auto& local = threadCollisions[threadIndex];

			for (size_t i = start; i < end; i++)
			{
				const CellRange& range = cellRanges[i];

				for (size_t i = range.startIndex; i < range.startIndex + range.count; ++i)
				{
					for (size_t j = i + 1; j < range.startIndex + range.count; ++j)
					{
						Entity e1 = entityPairs[i].first;
						Entity e2 = entityPairs[j].first;

						if (e1 == e2) continue;

						//// Order-independent pair
						//Entity a = std::min(e1, e2);
						//Entity b = std::max(e1, e2);
						//auto pairKey = std::make_pair(a, b);

						//// Skip if we've already processed this pair
						//if (processedPairs.find(pairKey) != processedPairs.end())
						//	continue;

						//processedPairs.insert(pairKey);

						if (CheckCollision(e1, e2))
							local.emplace_back(e1, e2);
					}
				}
			}
		};

	size_t chunkSize = (cellRanges.size() + numThreads - 1) / numThreads;

	for (size_t t = 0; t < numThreads; ++t) 
	{
		size_t start = t * chunkSize;
		size_t end = std::min(start + chunkSize, cellRanges.size());
		if (start >= end) break;

		threads.emplace_back(processRangeChunk, start, end, t);
	}

	for (auto& thread : threads)
		thread.join();

	std::vector<std::pair<Entity, Entity>> collisions;

	size_t total = 0;
	for (auto& v : threadCollisions)
	{
		total += v.size();
	}
	collisions.reserve(total);

	for (auto& v : threadCollisions)
	{
		collisions.insert(collisions.end(), std::make_move_iterator(v.begin()), std::make_move_iterator(v.end()));
	}

	for (int i = 0; i < 10; i++)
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

	for (int i = 0; i < 5; i++)
	{
		for (auto& collision : collisions)
		{
			Entity e1 = collision.first;
			Entity e2 = collision.second;

			Vec3 distance = positions[e1] - positions[e2];
			Vec3 normal = distance.normalized();
			float penetration = (sizes[e1].x * 0.5f + sizes[e2].x * 0.5f) - distance.magnitude();

			float newPenetration = (penetration - 0.01f) > 0.0f ? (penetration - 0.01f) : 0.0f;
			Vec3 correction = normal * (newPenetration * 0.2f / 2.0f);

			positions[e1] += correction * 0.5f;
			positions[e2] -= correction * 0.5f;
		}
	}

	/*for (auto& collision : collisions)
	{
		ResolveCollision(collision.first, collision.second);
	}*/
}
