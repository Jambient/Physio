#pragma once
#include "Vec3.h"
#include "Definitions.h"
#include "PhysicsConfig.h"
#include "UniformGrid.h"
#include "TaskScheduler.h"
#include <cstdint>
#include <vector>

struct CollisionManifold
{
	uint32_t sphereA;
	uint32_t sphereB;
	Vec3 normal;
};

// planes are used for the walls and floor
struct Plane
{
	Vec3 normal;
	float distance;
};

struct PlaneContact
{
	uint32_t sphere;
	uint32_t plane;
};

// padded to avoid false sharing
struct alignas(64) PaddedChunkCollisions
{
	std::vector<CollisionManifold> collisions;
	std::vector<PlaneContact> planeContacts;
};

class World
{
public:
	World(const PhysicsConfig& physicsConfig = PhysicsConfig());
	~World();

	void AddSphere(const Vec3& position, const Vec3& velocity, const Vec3& color);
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

	void BuildCollisionsChunk(size_t chunk);
	void BuildCollisionsForRange(size_t startIndex, size_t endIndex, std::vector<CollisionManifold>& collisions);
	void BuildPlaneContactsForRange(size_t startIndex, size_t endIndex, std::vector<PlaneContact>& planeContacts);
	static void TestRange(const Vec3* spherePositions, uint32_t sphere, uint32_t first, uint32_t last, float diameterSquared, std::vector<CollisionManifold>& collisions);

public:
	PhysicsConfig config;

	size_t lastCollisionCount = 0;

	// sphere data ordered by the grid cell its in
	std::vector<Vec3> positions;
	std::vector<Vec3> velocities;
	std::vector<Vec3> colors;

	UniformGrid* grid;

private:
	std::vector<uint32_t> m_cellStarts;
	std::vector<uint32_t> m_cellCursors;
	std::vector<uint32_t> m_sphereCells;

	// sorted copies that get swapped with the sphere data
	std::vector<Vec3> m_sortedPositions;
	std::vector<Vec3> m_sortedVelocities;
	std::vector<Vec3> m_sortedColors;

	static const int planeCount = 5;
	Plane m_planes[planeCount] = {};

	std::vector<PaddedChunkCollisions> m_chunkCollisions;
	enki::TaskScheduler m_scheduler;
	CollisionTaskSet m_collisionTask;
};
