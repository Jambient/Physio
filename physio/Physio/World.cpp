#include "World.h"
#include <stdexcept>
#include <algorithm>
#include <unordered_set>
#include <concurrent_vector.h>
#include "Profiler.h"
#include "GlobalValues.h"

#include "TrackerMacros.h"

struct
{
	bool operator() (const EntityIndexPair& a, const EntityIndexPair& b) const { return a.second < b.second; }
}
entityPairLess;

World::World() : threadPool(20)
{
	for (Entity index = 0; index < MAX_OBJECTS; index++)
	{
		availableIndexes.push(index);
	}
	activeEntities.reserve(MAX_OBJECTS);

	Vec3 minPos = Vec3(GlobalValues::SceneBounds::Min.x, 0.0f, GlobalValues::SceneBounds::Min.z);
	Vec3 maxPos = Vec3(GlobalValues::SceneBounds::Max.x, 50.0f, GlobalValues::SceneBounds::Max.z);
	grid = new UniformGrid(minPos, maxPos, 4.0f);

	entityPairs.reserve(activeEntities.size());
	cellRanges.reserve(entityPairs.size() / 2);

	arena = new ArenaAllocator(MAX_OBJECTS * sizeof(CollisionManifold));
}
 
World::~World()
{
	delete grid;
	delete arena;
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

void World::BuildGrid()
{
	PROFILE_START("Process Chunks");
	ProcessAllChunks();
	PROFILE_END(); // Process Chunks

	if (entityPairs.empty()) return;

	PROFILE_START("Sort Pairs");
	BuildCellRanges();
	PROFILE_END(); // Sort Pairs
}

uint64_t makePairKey(Entity a, Entity b)
{
	Entity minId = std::min(a, b);
	Entity maxId = std::max(a, b);
	return (static_cast<uint64_t>(minId) << 32) | maxId;
}

int countDuplicateCollisions(const std::vector<CollisionManifold>& collisions)
{
	std::unordered_set<uint64_t> set;
	GlobalValues::Debug::Duplicates.clear();
	int duplicates = 0;

	for (const auto& manifold : collisions)
	{
		uint64_t key = makePairKey(manifold.entityA, manifold.entityB);

		if (set.find(key) != set.end())
		{
			duplicates++;
			GlobalValues::Debug::Duplicates.insert(key);
		}
		else
		{
			set.insert(key);
		}
	}

	return duplicates;
}

void World::Update(float deltaTime)
{
	Vec3 minPos = Vec3(GlobalValues::SceneBounds::Min.x, 0.0f, GlobalValues::SceneBounds::Min.z);
	Vec3 maxPos = Vec3(GlobalValues::SceneBounds::Max.x, 50.0f, GlobalValues::SceneBounds::Max.z);

	grid->SetMinMax(minPos, maxPos);
	grid->SetCellSize(GlobalValues::Physics::GridSize);

	PROFILE_START("Build Grid");
	BuildGrid();
	PROFILE_END(); // Build Grid

	PROFILE_START("Build Collisions");
	//std::vector<CollisionManifold> collisions;
	CollisionManifold* collisions = nullptr;
	arena->Reset();
	BuildCollisions(collisions);
	PROFILE_END(); // Build Collisions

	PROFILE_START("Count Duplicate");
	//GlobalValues::Debug::DuplicateCount = countDuplicateCollisions(collisions);
	PROFILE_END();

	PROFILE_START("Iterate Velocities");
	IterateVelocities(collisions);
	PROFILE_END(); // Iterate Velocities

	PROFILE_START("Iterate Positions");
	IteratePositions(collisions);
	PROFILE_END(); // Iterate Positions

	PROFILE_START("Integrate Entities");
	IntegrateEntities(deltaTime);
	PROFILE_END(); // Intergrate Entities
}

void World::ProcessAllChunks()
{
	entityPairs.clear();

	const size_t numThreads = GlobalValues::Physics::ProcessChunksThreads;
	std::vector<std::vector<EntityIndexPair>> threadPairs(numThreads);

	const size_t chunkSize = (activeEntities.size() + numThreads - 1) / numThreads;

	std::vector<std::future<void>> futures;
	futures.reserve(numThreads);

	for (size_t t = 0; t < numThreads; ++t)
	{
		size_t start = t * chunkSize;
		size_t end = std::min(start + chunkSize, activeEntities.size());
		if (start >= end) break;

		futures.push_back(threadPool.enqueue(&World::ProcessChunk, this, start, end, t, std::ref(threadPairs)));
	}

	for (auto& future : futures)
		future.get();

	MergeThreadPairs(threadPairs);
}

void World::MergeThreadPairs(std::vector<std::vector<EntityIndexPair>>& threadPairs)
{
	size_t totalPairs = 0;
	for (auto& vec : threadPairs)
		totalPairs += vec.size();

	entityPairs.reserve(totalPairs);

	for (auto& vec : threadPairs)
		std::move(vec.begin(), vec.end(), std::back_inserter(entityPairs));
}

void World::BuildCellRanges()
{
	SortEntityPairs();

	cellRanges.clear();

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
}

void World::IntegrateEntities(float deltaTime)
{
	const float floorY = 0.0f;
	const float dampening = 0.7f;

	for (Entity object : activeEntities)
	{
		velocities[object].y += GlobalValues::Physics::Gravity * deltaTime;
		positions[object] += velocities[object] * deltaTime;

		if (positions[object].y - sizes[object].y / 2.0f < floorY)
		{
			positions[object].y = floorY + sizes[object].y / 2.0f;
			velocities[object].y = -velocities[object].y * dampening;
		}

		Vec3 halfSize = sizes[object] * 0.5f;
		float minXBound = GlobalValues::SceneBounds::Min.x + halfSize.x;
		float maxXBound = GlobalValues::SceneBounds::Max.x - halfSize.x;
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

		float minZBound = GlobalValues::SceneBounds::Min.z + halfSize.z;
		float maxZBound = GlobalValues::SceneBounds::Max.z - halfSize.z;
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
}

void World::BuildCollisions(CollisionManifold* collisions)
{
	const size_t numThreads = GlobalValues::Physics::BuildCollisionsThreads;
	std::vector<std::vector<CollisionManifold>> threadCollisions(numThreads);

	const size_t chunkSize = (cellRanges.size() + numThreads - 1) / numThreads;

	std::vector<std::future<void>> futures;
	futures.reserve(numThreads);

	for (size_t t = 0; t < numThreads; ++t)
	{
		const size_t start = t * chunkSize;
		const size_t end = std::min(start + chunkSize, cellRanges.size());
		if (start >= end) break;

		futures.push_back(threadPool.enqueue(&World::BuildCollisionsForRange, this, start, end, t, std::ref(threadCollisions)));
	}

	for (auto& future : futures)
		future.get();

	// Merge
	size_t totalCollisions = 0;
	for (auto& vec : threadCollisions)
		totalCollisions += vec.size();

	GlobalValues::Debug::CollisionCount = totalCollisions;

	for (const auto& vec : threadCollisions)
	{
		for (const CollisionManifold& manifold : vec)
		{
			void* ptr = arena->Allocate(sizeof(CollisionManifold), alignof(CollisionManifold));
			CollisionManifold* manifoldPtr = new (ptr) CollisionManifold();
			memcpy(manifoldPtr, &manifold, sizeof(CollisionManifold));

			manifoldPtr->next = collisions;
			collisions = manifoldPtr;
		}
	}
}

void World::IterateVelocities(CollisionManifold* collisions)
{
	for (int i = 0; i < GlobalValues::Physics::VelocityIterations; ++i)
	{
		CollisionManifold* current = collisions;

		while (current != nullptr)
		{
			Vec3 relativeVelocity = velocities[current->entityA] - velocities[current->entityB];

			// Compute the relative velocity along the normal
			float impulse = Vec3::Dot(relativeVelocity, current->normal);

			// Ignore collision if objects are moving away from each other
			if (impulse > 0.0f) {
				continue;
			}

			// Compute the collision impulse scalar
			float e = 0.1f; // Coefficient of restitution (0 = inelastic, 1 = elastic)
			float dampening = 0.9f; // Dampening factor (0.9 = 10% energy reduction)
			float j = -(1.0f + e) * impulse * dampening;

			velocities[current->entityA] += current->normal * j;
			velocities[current->entityB] -= current->normal * j;

			current = current->next;
		}
	}
}

void World::IteratePositions(CollisionManifold* collisions)
{
	for (int i = 0; i < GlobalValues::Physics::PositionIterations; ++i)
	{
		CollisionManifold* current = collisions;

		while (current != nullptr)
		{
			Entity e1 = current->entityA;
			Entity e2 = current->entityB;

			Vec3 delta = positions[e1] - positions[e2];
			float distance = delta.magnitude();

			float radiusA = sizes[e1].x * 0.5f;
			float radiusB = sizes[e2].x * 0.5f;
			float penetration = radiusA + radiusB - distance;

			if (penetration <= 0.0f)
			{
				continue;
			}

			float correctedPenetration = std::max(penetration - 0.01f, 0.0f);

			Vec3 correction = current->normal * (correctedPenetration * GlobalValues::Physics::PositionCorrection);

			positions[e1] += correction * 0.5f;
			positions[e2] -= correction * 0.5f;

			current = current->next;
		}
	}
}

void World::SortEntityPairs()
{
	// sorts entity pairs using counting sort
	const size_t maximumValue = grid->m_resolution.x * grid->m_resolution.y * grid->m_resolution.z;
	const size_t arraySize = entityPairs.size();
	if (arraySize == 0 || maximumValue == 0) return;

	// count frequency of each element
	std::vector<size_t> count(maximumValue + 1, 0);
	for (const EntityIndexPair& pair : entityPairs)
	{
		count[pair.second + 1]++;
	}

	// compute prefix sum
	for (size_t i = 1; i <= maximumValue; ++i)
		count[i] += count[i - 1];

	// build output array
	std::vector<EntityIndexPair> sorted(arraySize);
	for (const EntityIndexPair& pair : entityPairs)
	{
		sorted[count[pair.second]++] = pair;
	}

	entityPairs.swap(sorted);
}

void World::ProcessChunk(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<EntityIndexPair>>& threadPairs)
{
	auto& localPairs = threadPairs[threadIndex];
	localPairs.reserve((endIndex - startIndex) * 8);

	for (size_t i = startIndex; i < endIndex; ++i)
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
}

void World::BuildCollisionsForRange(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<CollisionManifold>>& threadCollisions)
{
	auto& local = threadCollisions[threadIndex];
	local.reserve((endIndex - startIndex) * 8);

	for (size_t c = startIndex; c < endIndex; ++c)
	{
		const CellRange& range = cellRanges[c];
		const size_t begin = range.startIndex;
		const size_t rangeEnd = begin + range.count;

		// cell has to have more than 1 object for a collision to occur
		if (range.count <= 1)
			continue;

		for (size_t i = begin; i < rangeEnd - 1; ++i)
		{
			int collisionCount = GlobalValues::Physics::MaxPerObjectCollisions;

			const Entity e1 = entityPairs[i].first;
			for (size_t j = i + 1; j < rangeEnd; ++j)
			{
				const Entity e2 = entityPairs[j].first;
				if (CheckCollision(e1, e2))
				{
					collisionCount--;
					local.push_back({ e1, e2, (positions[e1] - positions[e2]).normalized() });

					if (collisionCount == 0)
					{
						break;
					}
				}
			}
		}
	}
}
