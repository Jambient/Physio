#include "World.h"
#include <stdexcept>
#include <algorithm>
#include "Profiler.h"

#include "TrackerMacros.h"

static const int forwardRows[4][2] = { { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } };

World::World(const PhysicsConfig& physicsConfig) : config(physicsConfig), m_threadPool(20)
{
	positions.reserve(MAX_OBJECTS);
	velocities.reserve(MAX_OBJECTS);
	colors.reserve(MAX_OBJECTS);

	// bounds are set at the start of every update
	grid = new UniformGrid(Vec3(), Vec3(), 2.0f * config.sphereRadius);
}

World::~World()
{
	delete grid;
}

void World::AddSphere(const Vec3& position, const Vec3& velocity, const Vec3& color)
{
	if (positions.size() >= MAX_OBJECTS)
	{
		throw std::runtime_error("Unable to add any more spheres");
	}

	positions.push_back(position);
	velocities.push_back(velocity);
	colors.push_back(color);
}

void World::Clear()
{
	positions.clear();
	velocities.clear();
	colors.clear();
}

void World::BuildGrid()
{
	PROFILE_SCOPE("Build Grid");

	// make the height of the grid encapsulate all spheres
	float topY = 0.0f;
	for (const Vec3& position : positions)
	{
		topY = std::max(topY, position.y + config.sphereRadius);
	}

	grid->SetMinMax(Vec3(config.boundsMin.x, 0.0f, config.boundsMin.z), Vec3(config.boundsMax.x, topY, config.boundsMax.z));
	grid->SetCellSize(2.0f * config.sphereRadius);

	SortSpheres();
}

void World::SortSpheres()
{
	PROFILE_SCOPE("Sort Spheres");

	// counting sort of the spheres by the cell their centre is in
	const size_t sphereCount = positions.size();
	const size_t cellCount = static_cast<size_t>(grid->resolution.x) * grid->resolution.y * grid->resolution.z;

	m_sphereCells.resize(sphereCount);
	m_cellStarts.assign(cellCount + 1, 0);

	for (size_t i = 0; i < sphereCount; i++)
	{
		const uint32_t cell = static_cast<uint32_t>(grid->CellToID(grid->WorldToCell(positions[i])));
		m_sphereCells[i] = cell;
		m_cellStarts[cell + 1]++;
	}

	// prefix sum turns the counts into where each cell starts
	for (size_t cell = 0; cell < cellCount; cell++)
	{
		m_cellStarts[cell + 1] += m_cellStarts[cell];
	}

	m_cellCursors.assign(m_cellStarts.begin(), m_cellStarts.end() - 1);
	m_sortedPositions.resize(sphereCount);
	m_sortedVelocities.resize(sphereCount);
	m_sortedColors.resize(sphereCount);

	for (size_t i = 0; i < sphereCount; i++)
	{
		const uint32_t target = m_cellCursors[m_sphereCells[i]]++;
		m_sortedPositions[target] = positions[i];
		m_sortedVelocities[target] = velocities[i];
		m_sortedColors[target] = colors[i];
	}

	positions.swap(m_sortedPositions);
	velocities.swap(m_sortedVelocities);
	colors.swap(m_sortedColors);
}

void World::Update(float deltaTime)
{
	BuildGrid();

	std::vector<CollisionManifold> collisions;
	BuildCollisions(collisions);

	IterateVelocities(collisions);
	IteratePositions(collisions);
	IntegrateEntities(deltaTime);
}

void World::IntegrateEntities(float deltaTime)
{
	PROFILE_SCOPE("Integrate Entities");

	const float floorY = 0.0f;
	const float dampening = 0.7f;
	const float radius = config.sphereRadius;

	// walls are moved in by the radius so the sphere surface touches them
	const float minXBound = config.boundsMin.x + radius;
	const float maxXBound = config.boundsMax.x - radius;
	const float minZBound = config.boundsMin.z + radius;
	const float maxZBound = config.boundsMax.z - radius;

	for (size_t i = 0; i < positions.size(); i++)
	{
		Vec3& position = positions[i];
		Vec3& velocity = velocities[i];

		velocity.y += config.gravity * deltaTime;
		position += velocity * deltaTime;

		if (position.y - radius < floorY)
		{
			position.y = floorY + radius;
			velocity.y = -velocity.y * dampening;
		}

		if (position.x < minXBound)
		{
			position.x = minXBound;
			velocity.x = -velocity.x * dampening;
		}
		else if (position.x > maxXBound)
		{
			position.x = maxXBound;
			velocity.x = -velocity.x * dampening;
		}

		if (position.z < minZBound)
		{
			position.z = minZBound;
			velocity.z = -velocity.z * dampening;
		}
		else if (position.z > maxZBound)
		{
			position.z = maxZBound;
			velocity.z = -velocity.z * dampening;
		}
	}
}

void World::BuildCollisions(std::vector<CollisionManifold>& collisions)
{
	PROFILE_SCOPE("Build Collisions");

	const size_t numThreads = config.buildCollisionsThreads;
	std::vector<std::vector<CollisionManifold>> threadCollisions(numThreads);

	const size_t chunkSize = (positions.size() + numThreads - 1) / numThreads;

	std::vector<std::future<void>> futures;
	futures.reserve(numThreads);

	for (size_t t = 0; t < numThreads; ++t)
	{
		const size_t start = t * chunkSize;
		const size_t end = std::min(start + chunkSize, positions.size());
		if (start >= end) break;

		futures.push_back(m_threadPool.enqueue(&World::BuildCollisionsForRange, this, start, end, t, std::ref(threadCollisions)));
	}

	for (auto& future : futures)
		future.get();

	// Merge
	size_t totalCollisions = 0;
	for (auto& vec : threadCollisions)
		totalCollisions += vec.size();

	lastCollisionCount = totalCollisions;
	collisions.reserve(totalCollisions);

	for (auto& vec : threadCollisions)
		std::move(vec.begin(), vec.end(), std::back_inserter(collisions));
}

void World::IterateVelocities(std::vector<CollisionManifold>& collisions)
{
	PROFILE_SCOPE("Iterate Velocities");

	for (int i = 0; i < config.velocityIterations; ++i)
	{
		for (const CollisionManifold& collision : collisions)
		{
			Vec3 relativeVelocity = velocities[collision.sphereA] - velocities[collision.sphereB];

			// compute the relative velocity along the normal
			float normalVelocity = Vec3::Dot(relativeVelocity, collision.normal);

			// ignore collision if objects are moving away from each other
			if (normalVelocity > 0.0f) {
				continue;
			}

			// hardcoded 0.5 because all spheres have equal mass
			float j = -(1.0f + config.restitution) * normalVelocity * 0.5f;

			velocities[collision.sphereA] += collision.normal * j;
			velocities[collision.sphereB] -= collision.normal * j;
		}
	}
}

void World::IteratePositions(std::vector<CollisionManifold>& collisions)
{
	PROFILE_SCOPE("Iterate Positions");

	const float diameter = 2.0f * config.sphereRadius;

	for (int i = 0; i < config.positionIterations; ++i)
	{
		for (const CollisionManifold& collision : collisions)
		{
			const uint32_t a = collision.sphereA;
			const uint32_t b = collision.sphereB;

			Vec3 delta = positions[a] - positions[b];
			float distance = delta.magnitude();

			float penetration = diameter - distance;

			if (penetration <= 0.0f)
			{
				continue;
			}

			float correctedPenetration = std::max(penetration - 0.01f, 0.0f);

			Vec3 correction = collision.normal * (correctedPenetration * config.positionCorrection);

			positions[a] += correction * 0.5f;
			positions[b] -= correction * 0.5f;
		}
	}
}

// test one sphere against a range of others
void World::TestRange(const Vec3* spherePositions, uint32_t sphere, uint32_t first, uint32_t last, float diameterSquared, std::vector<CollisionManifold>& collisions)
{
	const Vec3 position = spherePositions[sphere];
	for (uint32_t other = first; other < last; ++other)
	{
		const Vec3 delta = position - spherePositions[other];
		if (Vec3::Dot(delta, delta) < diameterSquared)
		{
			collisions.push_back({ sphere, other, delta.normalized() });
		}
	}
}

void World::BuildCollisionsForRange(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<CollisionManifold>>& threadCollisions)
{
	auto& local = threadCollisions[threadIndex];
	local.reserve((endIndex - startIndex) * 8);

	const float diameter = 2.0f * config.sphereRadius;
	const float diameterSquared = diameter * diameter;

	// threads get local copies
	const Vec3* spherePositions = positions.data();
	const uint32_t* cellStarts = m_cellStarts.data();
	const IVec3 resolution = grid->resolution;
	const int layerSize = resolution.x * resolution.y;

	for (size_t i = startIndex; i < endIndex; ++i)
	{
		const uint32_t sphere = static_cast<uint32_t>(i);
		const IVec3 cell = grid->WorldToCell(spherePositions[i]);
		
		const int minX = std::max(cell.x - 1, 0);
		const int maxX = std::min(cell.x + 1, resolution.x - 1);
		const int rowStart = cell.y * resolution.x + cell.z * layerSize;
		
		// testing spheres within its own cell
		TestRange(spherePositions, sphere, sphere + 1, cellStarts[rowStart + maxX + 1], diameterSquared, local);

		for (const auto& row : forwardRows)
		{
			const int y = cell.y + row[0];
			const int z = cell.z + row[1];
			if (y < 0 || y >= resolution.y || z >= resolution.z)
				continue;

			const int neighbourRowStart = y * resolution.x + z * layerSize;
			TestRange(spherePositions, sphere, cellStarts[neighbourRowStart + minX], cellStarts[neighbourRowStart + maxX + 1], diameterSquared, local);
		}
	}
}
