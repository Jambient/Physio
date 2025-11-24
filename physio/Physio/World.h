#pragma once
#include "Vec3.h"
#include "globals.h"
#include "UniformGrid.h"
#include "ThreadPool.h"
#include "ArenaResource.h"
#include "ArenaAllocator.h"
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
	CollisionManifold* next;
};

class World
{
public:
	World();
	~World();

	Entity CreateEntity(const Vec3& position, const Vec3& size, const Vec3& velocity, const Vec3& color, GeometryType geometry);

	inline bool CheckCollision(Entity e1, Entity e2) noexcept;

	void BuildGrid();

	void Update(float deltaTime);

private:
	void ProcessAllChunks();
	void MergeThreadPairs(std::vector<std::vector<EntityIndexPair>>& threadPairs);
	void BuildCellRanges();
	void IntegrateEntities(float deltaTime);
	void BuildCollisions(CollisionManifold* collisions);
	void IterateVelocities(CollisionManifold* collisions);
	void IteratePositions(CollisionManifold* collisions);

	void SortEntityPairs();

	void ProcessChunk(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<EntityIndexPair>>& threadPairs);
	void BuildCollisionsForRange(size_t startIndex, size_t endIndex, size_t threadIndex, std::vector<std::vector<CollisionManifold>>& threadCollisions);

public:
	Vec3 positions[MAX_OBJECTS];
	Vec3 sizes[MAX_OBJECTS];
	Vec3 velocities[MAX_OBJECTS];
	Vec3 colors[MAX_OBJECTS];
	GeometryType geometries[MAX_OBJECTS];

	UniformGrid* grid;
	std::vector<Entity> activeEntities;

private:
	std::queue<Entity> availableIndexes;

	std::vector<EntityIndexPair> entityPairs;
	std::vector<CellRange> cellRanges;

	std::mutex entityPairsMutex;

	ThreadPool threadPool;

	ArenaAllocator* arena;
};