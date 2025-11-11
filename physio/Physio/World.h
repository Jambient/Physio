#pragma once
#include "Vec3.h"
#include "globals.h"
#include "UniformGrid.h"
#include "ThreadPool.h"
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
	int count;
};

class World
{
public:
	World();
	~World();

	Entity CreateEntity(const Vec3& position, const Vec3& size, const Vec3& velocity, const Vec3& color, GeometryType geometry);

	inline bool CheckCollision(Entity e1, Entity e2) noexcept;
	void ResolveCollision(Entity e1, Entity e2);

	void BuildGrid();

	void Update(float deltaTime);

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
};