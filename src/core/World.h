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

	void Update(float deltaTime);

private:
	// collision checking task for enki
	struct CollisionTaskSet : enki::ITaskSet
	{
		World* world = nullptr;
		void ExecuteRange(enki::TaskSetPartition range, uint32_t threadNumber) override;
	};

	void BuildGrid();
	void SortSpheres();
	void ApplyGravity(float deltaTime);
	void IntegratePositions(float deltaTime);
	void BuildCollisions();
	void IterateVelocities();
	void IteratePositions();
	float BounceVelocity(float normalVelocity) const;
	void WarmStart();

	void BuildCollisionsChunk(size_t chunk);
	void BuildCollisionsForRange(size_t startIndex, size_t endIndex, std::vector<CollisionManifold>& collisions);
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

	Plane m_planes[planeCount] = {};

	std::vector<uint32_t> m_ids;
	std::vector<uint32_t> m_sortedIds;

	ImpulseCache m_impulseCache;

	std::vector<PaddedChunkCollisions> m_chunkCollisions;
	enki::TaskScheduler m_scheduler;
	CollisionTaskSet m_collisionTask;
};
