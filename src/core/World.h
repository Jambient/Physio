#pragma once
#include <glm/vec3.hpp>
#include "Contacts.h"
#include "ImpulseCache.h"
#include "Definitions.h"
#include "PhysicsConfig.h"
#include "UniformGrid.h"
#include "TaskScheduler.h"
#include <cstdint>
#include <vector>

class World
{
public:
	World(const PhysicsConfig& physicsConfig = PhysicsConfig());
	~World();

	void AddSphere(const glm::vec3& position, const glm::vec3& velocity, const glm::vec3& color);
	void Clear();

	size_t SphereCount() const { return positions.size(); }

	// this is available for the debug sphere slab colouring
	const std::vector<Slab>& Slabs() const { return m_slabs; }

	// this is available for rendering interpolation
	const std::vector<uint32_t>& Ids() const { return m_ids; }

	void Update(float deltaTime);

private:
	// collision checking task for enki
	struct CollisionTaskSet : enki::ITaskSet
	{
		World* world = nullptr;
		void ExecuteRange(enki::TaskSetPartition range, uint32_t threadNumber) override;
	};

	enum class SolverPass
	{
		WarmStart,
		Velocity,
		Position
	};

	// slab solver task for enki
	struct SolverTaskSet : enki::ITaskSet
	{
		World* world = nullptr;
		SolverPass pass = SolverPass::Velocity;
		bool crossing = false;
		void ExecuteRange(enki::TaskSetPartition range, uint32_t threadNumber) override;
	};

	void BuildGrid();
	void BuildSlabs();
	void SortSpheres();
	void ApplyGravity(float deltaTime);
	void IntegratePositions(float deltaTime);
	void BuildCollisions();
	void IterateVelocities();
	void IteratePositions();
	float BounceVelocity(float normalVelocity) const;

	void RunSolverPhase(SolverPass pass, bool crossing);
	void SolveSlab(size_t slab, SolverPass pass, bool crossing);

	void WarmStartContacts(const std::vector<CollisionManifold>& collisions);
	void WarmStartPlanes(const std::vector<PlaneContact>& planeContacts);
	void SolveVelocityContacts(std::vector<CollisionManifold>& collisions);
	void SolveVelocityPlanes(std::vector<PlaneContact>& planeContacts);
	void SolvePositionContacts(const std::vector<CollisionManifold>& collisions);
	void SolvePositionPlanes(const std::vector<PlaneContact>& planeContacts);

	void BuildCollisionsChunk(size_t chunk);
	void BuildCollisionsForRange(const CollisionChunk& range, std::vector<CollisionManifold>& collisions, std::vector<CollisionManifold>& crossingCollisions);
	void PrepareTargetVelocities(PaddedChunkCollisions& chunk);
	void BuildPlaneContactsForRange(size_t startIndex, size_t endIndex, std::vector<PlaneContact>& planeContacts);
	static void TestRange(const glm::vec3* spherePositions, uint32_t sphere, uint32_t first, uint32_t last, float diameterSquared, std::vector<CollisionManifold>& collisions);

public:
	PhysicsConfig config;

	size_t lastCollisionCount = 0;

	// sphere data ordered by the grid cell its in
	std::vector<glm::vec3> positions;
	std::vector<glm::vec3> velocities;
	std::vector<glm::vec3> colors;

	UniformGrid* grid;

private:
	std::vector<uint32_t> m_cellStarts;
	std::vector<uint32_t> m_cellCursors;
	std::vector<uint32_t> m_sphereCells;

	// sorted copies that get swapped with the sphere data
	std::vector<glm::vec3> m_sortedPositions;
	std::vector<glm::vec3> m_sortedVelocities;
	std::vector<glm::vec3> m_sortedColors;

	Plane m_planes[kPlaneCount] = {};

	std::vector<uint32_t> m_ids;
	std::vector<uint32_t> m_sortedIds;

	ImpulseCache m_impulseCache;

	std::vector<Slab> m_slabs;
	std::vector<CollisionChunk> m_chunks;
	std::vector<PaddedChunkCollisions> m_chunkCollisions;
	enki::TaskScheduler m_scheduler;
	CollisionTaskSet m_collisionTask;
	SolverTaskSet m_solverTask;
};
