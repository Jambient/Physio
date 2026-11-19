#pragma once
#include "Vec3.h"
#include "Definitions.h"
#include "PhysicsConfig.h"
#include "UniformGrid.h"
#include "ThreadPool.h"
#include "ArenaResource.h"
#include <queue>
#include <thread>
#include <mutex>

enum class GeometryType
{
	BOX,
	SPHERE
};

typedef std::pair<Entity, size_t> EntityIndexPair;

struct CellRange
{
	size_t startIndex;
	size_t count;
};

struct CollisionManifold
{
	Entity entityA;
	Entity entityB;
	Vec3 normal;
};

class World
{
public:
	World(const PhysicsConfig& physicsConfig = PhysicsConfig());
	~World();

	Entity CreateEntity(const Vec3& position, float radius, const Vec3& velocity, const Vec3& color);
	void DeleteEntity(Entity entity);
	void DeleteAllEntities();

	inline bool CheckCollision(Entity e1, Entity e2) noexcept;

	void BuildGrid();

	void Update(float deltaTime);

private:
	void ProcessAllChunks();
	void MergeThreadPairs(std::vector<std::vector<EntityIndexPair>>& threadPairs);
	void BuildCellRanges();
	void IntegrateEntities(float deltaTime);
	void BuildCollisions(std::vector<CollisionManifold>& collisions);
	void IterateVelocities(std::vector<CollisionManifold>& collisions);
	void IteratePositions(std::vector<CollisionManifold>& collisions);

	void SortEntityPairs();

	void ProcessChunk(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<EntityIndexPair>>& threadPairs);
	void BuildCollisionsForRange(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<CollisionManifold>>& threadCollisions);

public:
	PhysicsConfig config;

	// The number of collisions found in the last update
	size_t lastCollisionCount = 0;

	Vec3 positions[MAX_OBJECTS];
	float radii[MAX_OBJECTS];
	Vec3 velocities[MAX_OBJECTS];
	Vec3 colors[MAX_OBJECTS];

	UniformGrid* grid;
	std::vector<Entity> activeEntities;

private:
	std::queue<Entity> availableIndexes;

	std::vector<EntityIndexPair> entityPairs;
	std::vector<CellRange> cellRanges;

	std::mutex entityPairsMutex;

	ThreadPool threadPool;
};