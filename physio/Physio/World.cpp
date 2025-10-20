#include "World.h"
#include <stdexcept>

World::World()
{
	for (Entity index = 0; index < MAX_OBJECTS; index++)
	{
		availableIndexes.push(index);
	}

	Vec3 minPos = Vec3(minX, 0.0f, minZ);
	Vec3 maxPos = Vec3(maxX, 200.0f, maxZ);
	grid = new UniformGrid(minPos, maxPos, 2.0f);
}

World::~World()
{
	delete grid;
}

Entity World::CreateEntity(const Vec3& position, const Vec3& size, const Vec3& velocity, const Vec3& color, GeometryType geometry)
{
	if (availableIndexes.empty())
	{
		throw std::runtime_error("Unable to create any more entities");
	}

	Entity entity = availableIndexes.front();
	availableIndexes.pop();

	positions[entity] = position;
	sizes[entity] = size;
	velocities[entity] = velocity;
	colors[entity] = color;
	geometries[entity] = geometry;
}

bool World::CheckCollision(Entity e1, Entity e2)
{
	return (std::abs(positions[e1].x - positions[e2].x) * 2 < (sizes[e1].x + sizes[e2].x)) &&
		(std::abs(positions[e1].y - positions[e2].y) * 2 < (sizes[e1].y + sizes[e2].y)) &&
		(std::abs(positions[e1].z - positions[e2].z) * 2 < (sizes[e1].z + sizes[e2].z));
}

void World::ResolveCollision(Entity e1, Entity e2)
{
	Vec3 normal = (positions[e1] - positions[e2]).normalized();
	Vec3 relativeVelocity = velocities[e1] - velocities[e2];

	// Compute the relative velocity along the normal
	float impulse = Vec3::Dot(relativeVelocity, normal);

	// Ignore collision if objects are moving away from each other
	if (impulse > 0) {
		return;
	}

	// Compute the collision impulse scalar
	float e = 0.01f; // Coefficient of restitution (0 = inelastic, 1 = elastic)
	float dampening = 0.9f; // Dampening factor (0.9 = 10% energy reduction)
	float j = -(1.0f + e) * impulse * dampening;

	velocities[e1] += normal * j;
	velocities[e2] -= normal * j;
}

void World::BuildGrid()
{
	grid->Clear();

	for (Entity object = 0; object < MAX_OBJECTS; object++) 
	{
		Vec3 cellPos = grid->WorldToCell(positions[object]);
		if (!grid->InBounds(cellPos)) continue;

		size_t gridIndex = grid->CellToID(cellPos);

		grid->bins[gridIndex].push_back(object);
	}

	for (size_t index = 0; index < grid->bins.size(); index++)
	{
		if (!grid->bins[index].empty())
		{
			grid->activeCells.push_back(index);
		}
	}
}

void World::Update(float deltaTime)
{
	const float floorY = 0.0f;
	const float dampening = 0.7f;

	for (Entity object = 0; object < MAX_OBJECTS; object++)
	{
		velocities[object].y += gravity * deltaTime;
		positions[object] += velocities[object] * deltaTime;

		if (positions[object].y - sizes[object].y / 2.0f < floorY)
		{
			positions[object].y = floorY + sizes[object].y / 2.0f;
			velocities[object].y = -velocities[object].y * dampening;
		}

		if (positions[object].x - sizes[object].x / 2.0f < minX || positions[object].x + sizes[object].x / 2.0f > maxX) {
			velocities[object].x = -velocities[object].x;
		}
		if (positions[object].z - sizes[object].z / 2.0f < minZ || positions[object].z + sizes[object].z / 2.0f > maxZ) {
			velocities[object].z = -velocities[object].z;
		}
	}

	BuildGrid();

	for (size_t cellIndex : grid->activeCells)
	{
		const std::vector<Entity>& cell = grid->bins[cellIndex];
		Vec3 cellPos = grid->IDToCell(cellIndex);

		for (size_t indexA = 0; indexA + 1 < cell.size(); indexA++)
		{
			for (size_t indexB = indexA + 1; indexB < cell.size(); indexB++)
			{
				if (CheckCollision(cell[indexA], cell[indexB]))
				{
					ResolveCollision(cell[indexA], cell[indexB]);
				}
			}
		}

		for (int dz = -1; dz <= 1; dz++)
		{
			for (int dy = -1; dy <= 1; dy++)
			{
				for (int dx = -1; dx <= 1; dx++)
				{
					if (dx == 0 && dy == 0 && dz == 0) continue;

					Vec3 neighbourCell = cellPos + Vec3(dx, dy, dz);
					if (!grid->InBounds(neighbourCell)) continue;

					uint64_t neighbourIndex = grid->CellToID(neighbourCell);
					const std::vector<Entity>& neighbour = grid->bins[neighbourIndex];
					if (neighbour.empty()) continue;

					for (Entity entityA : cell)
					{
						for (Entity entityB : neighbour)
						{
							if (CheckCollision(entityA, entityB))
							{
								ResolveCollision(entityA, entityB);
							}
						}
					}
				}
			}
		}
	}
}
