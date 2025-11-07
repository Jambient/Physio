#include "World.h"
#include <stdexcept>
#include <algorithm>
#include <unordered_set>
#include <concurrent_vector.h>
#include "Profiler.h"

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
	colliders.reserve(MAX_OBJECTS);

	Vec3 minPos = Vec3(minX, 0.0f, minZ);
	Vec3 maxPos = Vec3(maxX, 50.0f, maxZ);
	grid = new UniformGrid(minPos, maxPos, 4.0f);

	entityPairs.reserve(MAX_OBJECTS);
	cellRanges.reserve(entityPairs.size() / 2);
}

World::~World()
{
	delete grid;
}

bool World::CheckCollision(const CollisionObject& a, const CollisionObject& b)
{
	return (a.position - b.position).magnitude() < a.size.x * 0.5f + b.size.x * 0.5f;
	/*return (std::abs(positions[e1].x - positions[e2].x) * 2 < (sizes[e1].x + sizes[e2].x)) &&
		(std::abs(positions[e1].y - positions[e2].y) * 2 < (sizes[e1].y + sizes[e2].y)) &&
		(std::abs(positions[e1].z - positions[e2].z) * 2 < (sizes[e1].z + sizes[e2].z));*/
}

void World::ResolveCollision(CollisionObject& a, CollisionObject& b)
{
	Vec3 normal = (a.position - b.position).normalized();
	Vec3 relativeVelocity = a.velocity - b.velocity;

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

	a.velocity += normal * j;
	b.velocity -= normal * j;
}

void World::BuildGrid()
{
	//PROFILE_START("Process Chunks");

	//entityPairs.clear();
	//cellRanges.clear();

	//auto processChunk = [&](size_t start, size_t end)
	//	{
	//		std::vector<EntityIndexPair> localPairs;

	//		for (size_t i = start; i < end; i++)
	//		{
	//			Entity object = activeEntities[i];

	//			Vec3 halfSize = sizes[object] * 0.5f;
	//			Vec3 minCorner = positions[object] - halfSize;
	//			Vec3 maxCorner = positions[object] + halfSize;
	//			Vec3 corners[8] = {
	//				{ minCorner.x, minCorner.y, minCorner.z },
	//				{ maxCorner.x, minCorner.y, minCorner.z },
	//				{ minCorner.x, maxCorner.y, minCorner.z },
	//				{ maxCorner.x, maxCorner.y, minCorner.z },
	//				{ minCorner.x, minCorner.y, maxCorner.z },
	//				{ maxCorner.x, minCorner.y, maxCorner.z },
	//				{ minCorner.x, maxCorner.y, maxCorner.z },
	//				{ maxCorner.x, maxCorner.y, maxCorner.z },
	//			};

	//			std::unordered_set<size_t> uniqueCells;
	//			uniqueCells.reserve(8);

	//			for (const Vec3& corner : corners)
	//			{
	//				IVec3 cellPos = grid->WorldToCell(corner);
	//				if (!grid->InBounds(cellPos))
	//					continue;

	//				size_t gridIndex = grid->CellToID(cellPos);
	//				uniqueCells.insert(gridIndex);
	//			}

	//			for (size_t cellID : uniqueCells)
	//			{
	//				localPairs.push_back({ object, cellID });
	//			}
	//		}

	//		std::lock_guard<std::mutex> lock(entityPairsMutex);
	//		entityPairs.insert(entityPairs.end(), localPairs.begin(), localPairs.end());
	//	};

	//size_t numThreads = 2;//std::thread::hardware_concurrency();
	//std::vector<std::thread> threads;
	//size_t chunkSize = (activeEntities.size() + numThreads - 1) / numThreads;

	//for (size_t t = 0; t < numThreads; t++) {
	//	size_t start = t * chunkSize;
	//	size_t end = std::min(start + chunkSize, activeEntities.size());
	//	if (start >= end) break;  // in case there are fewer entities than threads
	//	threads.emplace_back(processChunk, start, end);
	//}

	//for (auto& thread : threads) {
	//	thread.join();
	//}

	//PROFILE_END(); // Process Chunks

	PROFILE_START("Process Chunks (Optimized)");

	entityPairs.clear();
	cellRanges.clear();

	const size_t numThreads = std::max(1u, std::thread::hardware_concurrency());
	std::vector<std::vector<EntityIndexPair>> threadPairs(numThreads);

	const size_t chunkSize = (colliders.size() + numThreads - 1) / numThreads;

	auto processChunk = [&](size_t start, size_t end, size_t threadIndex)
		{
			auto& localPairs = threadPairs[threadIndex];
			localPairs.reserve((end - start) * 8); // pre-reserve a rough upper bound

			const float cellSize = 4.0f; // assume you have this
			const float invCell = 1.0f / cellSize;

			for (size_t i = start; i < end; ++i)
			{
				const CollisionObject& object = colliders[i];
				const float radius = object.size.x * 0.5f;

				// Determine min/max cells spanned by this sphere
				const IVec3 minCell = grid->WorldToCell(object.position - Vec3(radius));
				const IVec3 maxCell = grid->WorldToCell(object.position + Vec3(radius));

				// For small spheres, most will only span 1–4 cells.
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
							localPairs.push_back({ i, cellID });
						}
					}
				}
			}
		};

	// Launch threads
	std::vector<std::thread> threads;
	threads.reserve(numThreads);

	for (size_t t = 0; t < numThreads; ++t)
	{
		size_t start = t * chunkSize;
		size_t end = std::min(start + chunkSize, colliders.size());
		if (start >= end) break;
		threads.emplace_back(processChunk, start, end, t);
	}

	for (auto& th : threads)
		th.join();

	// Merge all thread-local results (no locking)
	size_t totalPairs = 0;
	for (auto& vec : threadPairs)
		totalPairs += vec.size();
	entityPairs.reserve(totalPairs);

	for (auto& vec : threadPairs)
		entityPairs.insert(entityPairs.end(),
			std::make_move_iterator(vec.begin()),
			std::make_move_iterator(vec.end()));

	PROFILE_END(); // Process Chunks (Optimized)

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

	PROFILE_END(); // Sort Pairs
}

void World::Update(float deltaTime)
{
	const float floorY = 0.0f;
	const float dampening = 0.7f;

	PROFILE_START("Integrate Entities");

	for (CollisionObject& object : colliders)
	{
		object.velocity.y += gravity * deltaTime;
		object.position += object.velocity * deltaTime;

		if (object.position.y - object.size.y / 2.0f < floorY)
		{
			object.position.y = floorY + object.size.y / 2.0f;
			object.velocity.y = -object.velocity.y * dampening;
		}

		Vec3 halfSize = object.size * 0.5f;
		float minXBound = minX + halfSize.x;
		float maxXBound = maxX - halfSize.x;
		if (object.position.x < minXBound)
		{
			object.position.x = minXBound;
			object.velocity.x = -object.velocity.x * dampening;
		}
		else if (object.position.x > maxXBound)
		{
			object.position.x = maxXBound;
			object.velocity.x = -object.velocity.x * dampening;
		}

		float minZBound = minZ + halfSize.z;
		float maxZBound = maxZ - halfSize.z;
		if (object.position.z < minZBound)
		{
			object.position.z = minZBound;
			object.velocity.z = -object.velocity.z * dampening;
		}
		else if (object.position.z > maxZBound)
		{
			object.position.z = maxZBound;
			object.velocity.z = -object.velocity.z * dampening;
		}
	}

	PROFILE_END(); // Intergrate Entities

	PROFILE_START("Build Grid");
	BuildGrid();
	PROFILE_END(); // Build Grid

	/*std::unordered_set<std::pair<Entity, Entity>, PairHash> processedPairs;
	processedPairs.reserve(activeEntities.size() * 2);*/

	//PROFILE_START("Build Collisions");

	//size_t numThreads = std::max(1u, std::thread::hardware_concurrency());
	//std::vector<std::vector<std::pair<Entity, Entity>>> threadCollisions(numThreads);
	//std::vector<std::thread> threads;

	//auto processRangeChunk = [&](size_t start, size_t end, size_t threadIndex)
	//	{
	//		auto& local = threadCollisions[threadIndex];

	//		for (size_t i = start; i < end; i++)
	//		{
	//			const CellRange& range = cellRanges[i];

	//			for (size_t i = range.startIndex; i < range.startIndex + range.count; ++i)
	//			{
	//				for (size_t j = i + 1; j < range.startIndex + range.count; ++j)
	//				{
	//					Entity e1 = entityPairs[i].first;
	//					Entity e2 = entityPairs[j].first;

	//					if (e1 == e2) continue;

	//					//// Order-independent pair
	//					//Entity a = std::min(e1, e2);
	//					//Entity b = std::max(e1, e2);
	//					//auto pairKey = std::make_pair(a, b);

	//					//// Skip if we've already processed this pair
	//					//if (processedPairs.find(pairKey) != processedPairs.end())
	//					//	continue;

	//					//processedPairs.insert(pairKey);

	//					if (CheckCollision(e1, e2))
	//						local.emplace_back(e1, e2);
	//				}
	//			}
	//		}
	//	};

	//size_t chunkSize = (cellRanges.size() + numThreads - 1) / numThreads;

	//for (size_t t = 0; t < numThreads; ++t) 
	//{
	//	size_t start = t * chunkSize;
	//	size_t end = std::min(start + chunkSize, cellRanges.size());
	//	if (start >= end) break;

	//	threads.emplace_back(processRangeChunk, start, end, t);
	//}

	//for (auto& thread : threads)
	//	thread.join();

	//std::vector<std::pair<Entity, Entity>> collisions;

	//size_t total = 0;
	//for (auto& v : threadCollisions)
	//{
	//	total += v.size();
	//}
	//collisions.reserve(total);

	//for (auto& v : threadCollisions)
	//{
	//	collisions.insert(collisions.end(), std::make_move_iterator(v.begin()), std::make_move_iterator(v.end()));
	//}

	//PROFILE_END(); // Build Collisions

	PROFILE_START("Build Collisions (Fast)");

	const size_t numThreads = std::max(1u, std::thread::hardware_concurrency());
	std::vector<std::vector<std::pair<size_t, size_t>>> threadCollisions(numThreads);
	std::vector<std::thread> threads;

	const size_t chunkSize = (cellRanges.size() + numThreads - 1) / numThreads;

	auto CheckCollisionSq = [&](const CollisionObject& a, const CollisionObject& b) noexcept {
		Vec3 d = a.position - b.position;
		float r = 0.5f * (a.size.x + b.size.x);
		return Vec3::Dot(d, d) < r * r;
		};

	auto processRangeChunk = [&](size_t start, size_t end, size_t threadIndex)
		{
			auto& local = threadCollisions[threadIndex];
			// Rough pre-reserve assuming small cell occupancy
			local.reserve((end - start) * 8);

			for (size_t c = start; c < end; ++c)
			{
				const CellRange& range = cellRanges[c];
				const size_t begin = range.startIndex;
				const size_t rangeEnd = begin + range.count;

				if (range.count <= 1)
					continue; // No possible collisions

				for (size_t i = begin; i < rangeEnd - 1; ++i)
				{
					const CollisionObject& objectA = colliders[entityPairs[i].first];
					for (size_t j = i + 1; j < rangeEnd; ++j)
					{
						const CollisionObject& objectB = colliders[entityPairs[j].first];
						if (CheckCollisionSq(objectA, objectB))
						{
							local.emplace_back(entityPairs[i].first, entityPairs[j].first);
						}
					}
				}
			}
		};

	// Launch threads
	threads.reserve(numThreads);
	for (size_t t = 0; t < numThreads; ++t)
	{
		const size_t start = t * chunkSize;
		const size_t end = std::min(start + chunkSize, cellRanges.size());
		if (start >= end) break;
		threads.emplace_back(processRangeChunk, start, end, t);
	}

	for (auto& th : threads)
		th.join();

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

	for (int i = 0; i < 3; i++)
	{
		for (auto& collision : collisions)
		{
			CollisionObject& a = colliders[collision.first];
			CollisionObject& b = colliders[collision.second];

			Vec3 normal = (a.position - b.position).normalized();
			Vec3 relativeVelocity = a.velocity - b.velocity;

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

			a.velocity += normal * j;
			b.velocity -= normal * j;
		}
	}

	PROFILE_END(); // Iterate Velocities

	PROFILE_START("Iterate Positions");

	for (int i = 0; i < 2; i++)
	{
		for (auto& collision : collisions)
		{
			CollisionObject& a = colliders[collision.first];
			CollisionObject& b = colliders[collision.second];

			Vec3 distance = a.position - b.position;
			Vec3 normal = distance.normalized();
			float penetration = (a.size.x * 0.5f + b.size.x * 0.5f) - distance.magnitude();

			float newPenetration = (penetration - 0.01f) > 0.0f ? (penetration - 0.01f) : 0.0f;
			Vec3 correction = normal * (newPenetration * 0.2f / 2.0f);

			a.position += correction * 0.5f;
			b.position -= correction * 0.5f;
		}
	}

	PROFILE_END(); // Iterate Positions

	/*for (auto& collision : collisions)
	{
		ResolveCollision(collision.first, collision.second);
	}*/
}
