#pragma once
#include "Vec3.h"
#include "Definitions.h"
#include "PhysicsConfig.h"
#include "UniformGrid.h"
#include "ThreadPool.h"
#include <cstdint>
#include <vector>

struct CollisionManifold
{
	uint32_t sphereA;
	uint32_t sphereB;
	Vec3 normal;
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
	void BuildGrid();
	void SortSpheres();
	void IntegrateEntities(float deltaTime);
	void BuildCollisions(std::vector<CollisionManifold>& collisions);
	void IterateVelocities(std::vector<CollisionManifold>& collisions);
	void IteratePositions(std::vector<CollisionManifold>& collisions);

	void BuildCollisionsForRange(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<CollisionManifold>>& threadCollisions);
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

	ThreadPool m_threadPool;
};
