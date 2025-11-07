#pragma once
#include "Vec3.h"
#include "globals.h"
#include "UniformGrid.h"
#include <queue>
#include <thread>
#include <mutex>
#include <vector>

enum class GeometryType
{
	BOX,
	SPHERE
};

typedef std::pair<size_t, size_t> EntityIndexPair;

struct CellRange
{
	size_t startIndex;
	int count;
};

struct CollisionObject
{
	Vec3 position;
	Vec3 size;
	Vec3 velocity;
	Vec3 color;
	GeometryType geometry;
};

class World
{
public:
	World();
	~World();

	bool CheckCollision(const CollisionObject& a, const CollisionObject& b);
	void ResolveCollision(CollisionObject& a, CollisionObject& b);

	void BuildGrid();

	void Update(float deltaTime);

public:
	std::vector<CollisionObject> colliders;
	UniformGrid* grid;

private:

	std::vector<EntityIndexPair> entityPairs;
	std::vector<CellRange> cellRanges;

	std::mutex entityPairsMutex;
};