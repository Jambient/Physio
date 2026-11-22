#pragma once
#include "Vec3.h"
#include <cstdint>
#include <vector>

struct CollisionManifold
{
	uint32_t sphereA;
	uint32_t sphereB;
	Vec3 normal;
	float normalImpulse;
	float targetVelocity;
};

// planes are used for the walls and floor
struct Plane
{
	Vec3 normal;
	float distance;
};
constexpr uint32_t planeCount = 5;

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
	std::vector<CollisionManifold> collisions;
	std::vector<PlaneContact> planeContacts;
};
