#pragma once
#include <thread>
#include "Vec3.h"

struct PhysicsConfig
{
	// The cell size for each cell in the uniform grid
	float gridSize = 4.0f;

	// The dampening factor for resolution calculations
	float dampening = 0.9f;

	// The coefficient of restitution for resolution calculations
	float restitution = 0.1f;

	// Amount of times the velocity resolution will be run per object
	int velocityIterations = 3;

	// Amount of times the position resolution will be run per object
	int positionIterations = 2;

	// The percentage of the penetration depth that will be fixed
	float positionCorrection = 0.2f;

	// The maximum collisions allowed for a single object
	int maxPerObjectCollisions = 50;

	// The number of threads allocated for building collisions
	int buildCollisionsThreads = static_cast<int>(std::thread::hardware_concurrency());

	// The number of threads allocated for processing chunks
	int processChunksThreads = static_cast<int>(std::thread::hardware_concurrency());

	// The gravity constant in the simulation
	float gravity = -19.81f;

	// The walls of the scene on the x and z axes (y is ignored)
	Vec3 boundsMin = Vec3(-10.0f, 0.0f, -30.0f);
	Vec3 boundsMax = Vec3(30.0f, 0.0f, 30.0f);
};
