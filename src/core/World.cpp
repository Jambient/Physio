#include "World.h"
#include <stdexcept>
#include <algorithm>
#include <cmath>
#include <cassert>
#include <glm/geometric.hpp>
#include "Profiler.h"

#include "TrackerMacros.h"

// the amount of spheres in each chunk
static const size_t collisionChunkSize = 128;

static const int forwardRows[4][2] = { { 1, 0 }, { -1, 1 }, { 0, 1 }, { 1, 1 } };

World::World(const PhysicsConfig& physicsConfig) : config(physicsConfig)
{
	m_scheduler.Initialize(static_cast<uint32_t>(std::max(1, config.threadCount)));
	m_collisionTask.world = this;
	m_solverTask.world = this;
	// there are only a few slabs so hand them out one at a time
	m_solverTask.m_MinRange = 1;

	positions.reserve(MAX_OBJECTS);
	velocities.reserve(MAX_OBJECTS);
	colors.reserve(MAX_OBJECTS);
	m_ids.reserve(MAX_OBJECTS);

	// bounds are set at the start of every update
	grid = new UniformGrid(glm::vec3(), glm::vec3(), 2.0f * config.sphereRadius);
}

World::~World()
{
	delete grid;
}

void World::AddSphere(const glm::vec3& position, const glm::vec3& velocity, const glm::vec3& color)
{
	if (positions.size() >= MAX_OBJECTS)
	{
		throw std::runtime_error("Unable to add any more spheres");
	}

	// this is fine at the moment because spheres cannot be removed individually
	m_ids.push_back(static_cast<uint32_t>(positions.size()));

	positions.push_back(position);
	velocities.push_back(velocity);
	colors.push_back(color);
}

void World::Clear()
{
	positions.clear();
	velocities.clear();
	colors.clear();
	m_ids.clear();
	m_impulseCache.Clear();
}

void World::BuildGrid()
{
	PROFILE_SCOPE("Build Grid");

	// make the height of the grid encapsulate all spheres
	float topY = 0.0f;
	for (const glm::vec3& position : positions)
	{
		topY = std::max(topY, position.y + config.sphereRadius);
	}

	grid->SetMinMax(glm::vec3(config.boundsMin.x, 0.0f, config.boundsMin.z), glm::vec3(config.boundsMax.x, topY, config.boundsMax.z));
	grid->SetCellSize(2.0f * config.sphereRadius);

	SortSpheres();
	BuildSlabs();
}

void World::BuildSlabs()
{
	PROFILE_SCOPE("Build Slabs");

	const int layerSize = grid->resolution.x * grid->resolution.y;
	const int layerCount = grid->resolution.z;
	const uint32_t targetSpheres = static_cast<uint32_t>(std::max<size_t>(1, positions.size() / std::max(1, config.solverSlabCount)));

	m_slabs.clear();
	m_chunks.clear();

	// group layers into slabs of about the target sphere count
	// a slab has to be at least 2 layers thick
	int slabFirstLayer = 0;
	for (int z = 0; z < layerCount; z++)
	{
		const uint32_t sphereStart = m_cellStarts[slabFirstLayer * layerSize];
		const uint32_t sphereEnd = m_cellStarts[(z + 1) * layerSize];
		const int thickness = z - slabFirstLayer + 1;
		const bool isLastLayer = z == layerCount - 1;

		if (isLastLayer && thickness == 1 && !m_slabs.empty())
		{
			// handle the case when the last layer is not thick enough to be its own slab
			m_slabs.back().sphereEnd = sphereEnd;
			m_slabs.back().lastLayer = z;
		}
		else if (isLastLayer || (thickness >= 2 && sphereEnd - sphereStart >= targetSpheres))
		{
			m_slabs.push_back({ .sphereStart = sphereStart, .sphereEnd = sphereEnd, .lastLayer = z });
			slabFirstLayer = z + 1;
		}
	}

	// split each slab into chunks for the collision tasks
	uint32_t chunkCount = 0;
	for (Slab& slab : m_slabs)
	{
		slab.firstChunk = chunkCount;
		for (uint32_t start = slab.sphereStart; start < slab.sphereEnd; start += collisionChunkSize)
		{
			const uint32_t end = std::min(start + static_cast<uint32_t>(collisionChunkSize), slab.sphereEnd);
			m_chunks.push_back({ start, end, slab.lastLayer });
			chunkCount++;
		}
		slab.endChunk = chunkCount;
		slab.lastLayerStart = m_cellStarts[slab.lastLayer * layerSize];

		if (slab.lastLayer + 1 < layerCount)
		{
			slab.nextSlabFirstLayerEnd = m_cellStarts[(slab.lastLayer + 2) * layerSize];
		}
		else
		{
			slab.nextSlabFirstLayerEnd = slab.sphereEnd;
		}
	}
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
	m_sortedIds.resize(sphereCount);

	for (size_t i = 0; i < sphereCount; i++)
	{
		const uint32_t target = m_cellCursors[m_sphereCells[i]]++;
		m_sortedPositions[target] = positions[i];
		m_sortedVelocities[target] = velocities[i];
		m_sortedColors[target] = colors[i];
		m_sortedIds[target] = m_ids[i];
	}

	positions.swap(m_sortedPositions);
	velocities.swap(m_sortedVelocities);
	colors.swap(m_sortedColors);
	m_ids.swap(m_sortedIds);
}

void World::Update(float deltaTime)
{
	ApplyGravity(deltaTime);

	BuildGrid();
	BuildCollisions();

	IterateVelocities();
	IntegratePositions(deltaTime);
	IteratePositions();
}

void World::ApplyGravity(float deltaTime)
{
	PROFILE_SCOPE("Apply Gravity");

	const float gravityStep = config.gravity * deltaTime;
	for (glm::vec3& velocity : velocities)
	{
		velocity.y += gravityStep;
	}
}

void World::IntegratePositions(float deltaTime)
{
	PROFILE_SCOPE("Integrate Positions");

	for (size_t i = 0; i < positions.size(); i++)
	{
		positions[i] += velocities[i] * deltaTime;
	}
}

void World::BuildCollisions()
{
	PROFILE_SCOPE("Build Collisions");

	m_planes[0] = { glm::vec3(0.0f, 1.0f, 0.0f), 0.0f };
	m_planes[1] = { glm::vec3(1.0f, 0.0f, 0.0f), config.boundsMin.x };
	m_planes[2] = { glm::vec3(-1.0f, 0.0f, 0.0f), -config.boundsMax.x };
	m_planes[3] = { glm::vec3(0.0f, 0.0f, 1.0f), config.boundsMin.z };
	m_planes[4] = { glm::vec3(0.0f, 0.0f, -1.0f), -config.boundsMax.z };

	const size_t chunkCount = m_chunks.size();

	m_chunkCollisions.resize(chunkCount);
	for (PaddedChunkCollisions& chunk : m_chunkCollisions)
	{
		chunk.collisions.clear();
		chunk.crossingCollisions.clear();
		chunk.planeContacts.clear();
	}

	if (chunkCount > 0)
	{
		m_collisionTask.m_SetSize = static_cast<uint32_t>(chunkCount);
		m_scheduler.AddTaskSetToPipe(&m_collisionTask);
		m_scheduler.WaitforTask(&m_collisionTask);
	}

	lastCollisionCount = 0;
	for (const PaddedChunkCollisions& chunk : m_chunkCollisions)
		lastCollisionCount += chunk.collisions.size() + chunk.crossingCollisions.size();
}

void World::CollisionTaskSet::ExecuteRange(enki::TaskSetPartition range, uint32_t threadNumber)
{
	for (uint32_t chunk = range.start; chunk < range.end; chunk++)
	{
		world->BuildCollisionsChunk(chunk);
	}
}

void World::BuildCollisionsChunk(size_t chunk)
{
	const CollisionChunk& range = m_chunks[chunk];
	PaddedChunkCollisions& output = m_chunkCollisions[chunk];

	BuildCollisionsForRange(range, output.collisions, output.crossingCollisions);
	BuildPlaneContactsForRange(range.start, range.end, output.planeContacts);

	if (config.warmStarting)
	{
		m_impulseCache.Load(output, m_ids);
	}

	PrepareTargetVelocities(output);
}

void World::PrepareTargetVelocities(PaddedChunkCollisions& chunk)
{
	// the target velocity is the goal separating speed along the normal that the solver moves towards
	// it is calculated now when the velocities are unchanged by the warm starting and solver iterations

	for (CollisionManifold& collision : chunk.collisions)
	{
		const glm::vec3 relativeVelocity = velocities[collision.sphereA] - velocities[collision.sphereB];
		collision.targetVelocity = BounceVelocity(glm::dot(relativeVelocity, collision.normal));
	}

	for (CollisionManifold& collision : chunk.crossingCollisions)
	{
		const glm::vec3 relativeVelocity = velocities[collision.sphereA] - velocities[collision.sphereB];
		collision.targetVelocity = BounceVelocity(glm::dot(relativeVelocity, collision.normal));
	}

	for (PlaneContact& contact : chunk.planeContacts)
	{
		contact.targetVelocity = BounceVelocity(glm::dot(velocities[contact.sphere], m_planes[contact.plane].normal));
	}
}

void World::IterateVelocities()
{
	PROFILE_SCOPE("Iterate Velocities");

	if (config.warmStarting)
	{
		PROFILE_SCOPE("Warm Start");
		RunSolverPhase(SolverPass::WarmStart, false);
		RunSolverPhase(SolverPass::WarmStart, true);
	}

	for (int i = 0; i < config.velocityIterations; i++)
	{
		RunSolverPhase(SolverPass::Velocity, false);
		RunSolverPhase(SolverPass::Velocity, true);
	}

	if (config.warmStarting)
	{
		m_impulseCache.Store(m_chunkCollisions, m_ids);
	}
	else
	{
		m_impulseCache.Clear();
	}
}

void World::IteratePositions()
{
	PROFILE_SCOPE("Iterate Positions");

	for (int i = 0; i < config.positionIterations; i++)
	{
		RunSolverPhase(SolverPass::Position, false);
		RunSolverPhase(SolverPass::Position, true);
	}
}

void World::RunSolverPhase(SolverPass pass, bool crossing)
{
	// there are two phases for solving:
	// - internal phase: every slab processed at once excluding collisions between two slabs
	// - crossing phase: every boundary at once including only collisions between two slabs

	const size_t slabCount = crossing ? m_slabs.size() - 1 : m_slabs.size();
	if (m_slabs.empty() || slabCount == 0) return;

	if (slabCount == 1)
	{
		SolveSlab(0, pass, crossing);
		return;
	}

	m_solverTask.pass = pass;
	m_solverTask.crossing = crossing;
	m_solverTask.m_SetSize = static_cast<uint32_t>(slabCount);
	m_scheduler.AddTaskSetToPipe(&m_solverTask);
	m_scheduler.WaitforTask(&m_solverTask);
}

void World::SolverTaskSet::ExecuteRange(enki::TaskSetPartition range, uint32_t threadNumber)
{
	for (uint32_t slab = range.start; slab < range.end; slab++)
	{
		world->SolveSlab(slab, pass, crossing);
	}
}

void World::SolveSlab(size_t slabIndex, SolverPass pass, bool crossing)
{
	const Slab& slab = m_slabs[slabIndex];

	for (uint32_t chunkIndex = slab.firstChunk; chunkIndex < slab.endChunk; chunkIndex++)
	{
		PaddedChunkCollisions& chunk = m_chunkCollisions[chunkIndex];

#ifndef NDEBUG
		// debug only checks to confirm all threads in a single phase never touch the same sphere twice
		for (const CollisionManifold& collision : chunk.collisions)
		{
			assert(collision.sphereA >= slab.sphereStart && collision.sphereA < slab.sphereEnd);
			assert(collision.sphereB >= slab.sphereStart && collision.sphereB < slab.sphereEnd);
		}

		for (const CollisionManifold& collision : chunk.crossingCollisions)
		{
			assert(collision.sphereA >= slab.lastLayerStart && collision.sphereA < slab.sphereEnd);
			assert(collision.sphereB >= slab.sphereEnd && collision.sphereB < slab.nextSlabFirstLayerEnd);
		}

		for (const PlaneContact& contact : chunk.planeContacts)
		{
			assert(contact.sphere >= slab.sphereStart && contact.sphere < slab.sphereEnd);
		}
#endif

		if (crossing)
		{
			switch (pass)
			{
			case SolverPass::WarmStart: WarmStartContacts(chunk.crossingCollisions); break;
			case SolverPass::Velocity: SolveVelocityContacts(chunk.crossingCollisions); break;
			case SolverPass::Position: SolvePositionContacts(chunk.crossingCollisions); break;
			}
		}
		else
		{
			switch (pass)
			{
			case SolverPass::WarmStart:
				WarmStartContacts(chunk.collisions);
				WarmStartPlanes(chunk.planeContacts);
				break;
			case SolverPass::Velocity:
				SolveVelocityContacts(chunk.collisions);
				SolveVelocityPlanes(chunk.planeContacts);
				break;
			case SolverPass::Position:
				SolvePositionContacts(chunk.collisions);
				SolvePositionPlanes(chunk.planeContacts);
				break;
			}
		}
	}
}

void World::WarmStartContacts(const std::vector<CollisionManifold>& collisions)
{
	for (const CollisionManifold& collision : collisions)
	{
		velocities[collision.sphereA] += collision.normal * collision.normalImpulse;
		velocities[collision.sphereB] -= collision.normal * collision.normalImpulse;
	}
}

void World::WarmStartPlanes(const std::vector<PlaneContact>& planeContacts)
{
	for (const PlaneContact& contact : planeContacts)
	{
		velocities[contact.sphere] += m_planes[contact.plane].normal * contact.normalImpulse;
	}
}

void World::SolveVelocityContacts(std::vector<CollisionManifold>& collisions)
{
	for (CollisionManifold& collision : collisions)
	{
		glm::vec3 relativeVelocity = velocities[collision.sphereA] - velocities[collision.sphereB];

		// compute the relative velocity along the normal
		float normalVelocity = glm::dot(relativeVelocity, collision.normal);

		// hardcoded 0.5 because all spheres have equal mass
		float impulse = (collision.targetVelocity - normalVelocity) * 0.5f;

		// the total can be reduced but a contact can only ever push
		const float oldImpulse = collision.normalImpulse;
		collision.normalImpulse = std::max(oldImpulse + impulse, 0.0f);
		impulse = collision.normalImpulse - oldImpulse;

		velocities[collision.sphereA] += collision.normal * impulse;
		velocities[collision.sphereB] -= collision.normal * impulse;
	}
}

void World::SolveVelocityPlanes(std::vector<PlaneContact>& planeContacts)
{
	for (PlaneContact& contact : planeContacts)
	{
		const glm::vec3& normal = m_planes[contact.plane].normal;
		float normalVelocity = glm::dot(velocities[contact.sphere], normal);

		// the plane does not move so the sphere takes the whole impulse
		float impulse = contact.targetVelocity - normalVelocity;

		const float oldImpulse = contact.normalImpulse;
		contact.normalImpulse = std::max(oldImpulse + impulse, 0.0f);
		impulse = contact.normalImpulse - oldImpulse;

		velocities[contact.sphere] += normal * impulse;
	}
}

void World::SolvePositionContacts(const std::vector<CollisionManifold>& collisions)
{
	const float diameter = 2.0f * config.sphereRadius;

	for (const CollisionManifold& collision : collisions)
	{
		const uint32_t a = collision.sphereA;
		const uint32_t b = collision.sphereB;

		glm::vec3 delta = positions[a] - positions[b];
		float distance = glm::length(delta);

		float penetration = diameter - distance;

		if (penetration <= 0.0f)
		{
			continue;
		}

		float correctedPenetration = std::max(penetration - 0.01f, 0.0f);

		glm::vec3 correction = collision.normal * (correctedPenetration * config.positionCorrection);

		positions[a] += correction * 0.5f;
		positions[b] -= correction * 0.5f;
	}
}

void World::SolvePositionPlanes(const std::vector<PlaneContact>& planeContacts)
{
	for (const PlaneContact& contact : planeContacts)
	{
		const Plane& plane = m_planes[contact.plane];
		float penetration = plane.distance + config.sphereRadius - glm::dot(positions[contact.sphere], plane.normal);

		if (penetration <= 0.0f)
		{
			continue;
		}

		float correctedPenetration = std::max(penetration - 0.01f, 0.0f);

		positions[contact.sphere] += plane.normal * (correctedPenetration * config.positionCorrection);
	}
}

float World::BounceVelocity(float normalVelocity) const
{
	if (normalVelocity < -config.restitutionThreshold)
	{
		return -config.restitution * normalVelocity;
	}
	return 0.0f;
}

void World::BuildPlaneContactsForRange(size_t startIndex, size_t endIndex, std::vector<PlaneContact>& planeContacts)
{
	const float radius = config.sphereRadius;

	for (size_t i = startIndex; i < endIndex; i++)
	{
		for (uint32_t plane = 0; plane < kPlaneCount; plane++)
		{
			if (glm::dot(positions[i], m_planes[plane].normal) - radius < m_planes[plane].distance)
			{
				planeContacts.push_back({ static_cast<uint32_t>(i), plane, 0.0f, 0.0f });
			}
		}
	}
}

// test one sphere against a range of others
void World::TestRange(const glm::vec3* spherePositions, uint32_t sphere, uint32_t first, uint32_t last, float diameterSquared, std::vector<CollisionManifold>& collisions)
{
	const glm::vec3 position = spherePositions[sphere];
	for (uint32_t other = first; other < last; other++)
	{
		const glm::vec3 delta = position - spherePositions[other];
		const float distanceSquared = glm::dot(delta, delta);
		if (distanceSquared < diameterSquared)
		{
			const glm::vec3 normal = distanceSquared > 0.0f ? delta / std::sqrt(distanceSquared) : glm::vec3(0.0f);
			collisions.push_back({ sphere, other, normal, 0.0f, 0.0f });
		}
	}
}

void World::BuildCollisionsForRange(const CollisionChunk& range, std::vector<CollisionManifold>& collisions, std::vector<CollisionManifold>& crossingCollisions)
{
	const size_t startIndex = range.start;
	const size_t endIndex = range.end;

	const float diameter = 2.0f * config.sphereRadius;
	const float diameterSquared = diameter * diameter;

	// threads get local copies
	const glm::vec3* spherePositions = positions.data();
	const uint32_t* cellStarts = m_cellStarts.data();
	const glm::ivec3 resolution = grid->resolution;
	const int layerSize = resolution.x * resolution.y;

	for (size_t i = startIndex; i < endIndex; i++)
	{
		const uint32_t sphere = static_cast<uint32_t>(i);
		const glm::ivec3 cell = grid->WorldToCell(spherePositions[i]);
		
		const int minX = std::max(cell.x - 1, 0);
		const int maxX = std::min(cell.x + 1, resolution.x - 1);
		const int rowStart = cell.y * resolution.x + cell.z * layerSize;
		
		// testing spheres within its own cell
		TestRange(spherePositions, sphere, sphere + 1, cellStarts[rowStart + maxX + 1], diameterSquared, collisions);
		
		// determine which phase these contacts should go into.
		// if we are currently on a layer that is the last layer of a slab then they go into the crossing phase
		// since the contacts might include spheres in another slab
		std::vector<CollisionManifold>& nextLayerCollisions = cell.z == range.lastLayer ? crossingCollisions : collisions;

		for (const auto& row : forwardRows)
		{
			const int y = cell.y + row[0];
			const int z = cell.z + row[1];
			if (y < 0 || y >= resolution.y || z >= resolution.z)
				continue;

			const int neighbourRowStart = y * resolution.x + z * layerSize;
			std::vector<CollisionManifold>& target = row[1] == 0 ? collisions : nextLayerCollisions;
			TestRange(spherePositions, sphere, cellStarts[neighbourRowStart + minX], cellStarts[neighbourRowStart + maxX + 1], diameterSquared, target);
		}
	}
}
