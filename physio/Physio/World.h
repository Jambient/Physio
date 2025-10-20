#pragma once
#include "Vec3.h"
#include "globals.h"
#include "UniformGrid.h"
#include <queue>

enum class GeometryType
{
	BOX,
	SPHERE
};

class World
{
public:
	World();
	~World();

	Entity CreateEntity(const Vec3& position, const Vec3& size, const Vec3& velocity, const Vec3& color, GeometryType geometry);

	bool CheckCollision(Entity e1, Entity e2);
	void ResolveCollision(Entity e1, Entity e2);

	void BuildGrid();

	void Update(float deltaTime);

public:
	Vec3 positions[MAX_OBJECTS];
	Vec3 sizes[MAX_OBJECTS];
	Vec3 velocities[MAX_OBJECTS];
	Vec3 colors[MAX_OBJECTS];
	GeometryType geometries[MAX_OBJECTS];

private:
	std::queue<Entity> availableIndexes;
	UniformGrid* grid;
};