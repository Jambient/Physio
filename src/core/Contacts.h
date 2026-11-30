#pragma once
#include <glm/vec3.hpp>
#include <cstdint>
#include <vector>

struct CollisionManifold
{
	uint32_t sphereA;
	uint32_t sphereB;
	glm::vec3 normal;
	float normalImpulse;
	float targetVelocity;
};

// planes are used for the walls and floor
struct Plane
{
	glm::vec3 normal;
	float distance;
};
constexpr uint32_t kPlaneCount = 5;

struct PlaneContact
{
	uint32_t sphere;
	uint32_t plane;
	float normalImpulse;
	float targetVelocity;
};

// padded to avoid false sharing between threads
struct alignas(64) PaddedChunkCollisions
{
	std::vector<CollisionManifold> collisions; // collision that happen in the same slab
	std::vector<CollisionManifold> crossingCollisions; // collisions that happen across slab borders
	std::vector<PlaneContact> planeContacts;
};

// sphere indices for collision tasks
struct CollisionChunk
{
	uint32_t start;
	uint32_t end;
	int lastLayer;
};

// a run of at least 2 whole z layers of the grid
struct Slab
{
	uint32_t firstChunk;
	uint32_t endChunk;

	uint32_t sphereStart;
	uint32_t sphereEnd;

	// crossing phase
	uint32_t lastLayerStart;
	uint32_t nextSlabFirstLayerEnd;
	
	int lastLayer;
};
