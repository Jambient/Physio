#pragma once
#include <thread>
#include <glm/vec3.hpp>

struct PhysicsConfig
{
	// The radius of every sphere, the grid cell size is one diameter
	float sphereRadius = 0.5f;

	// The coefficient of restitution for resolution calculations
	float restitution = 0.1f;

	// Helps reduce jitter. Collisions closing slower than this do not bounce
	float restitutionThreshold = 1.0f;

	// Start each contact with the impulse it ended on last step
	bool warmStarting = true;

	// Amount of times the velocity resolution will be run per object
	int velocityIterations = 3;

	// Amount of times the position resolution will be run per object
	int positionIterations = 2;

	// The percentage of the penetration depth that will be fixed
	float positionCorrection = 0.2f;

	// How many slabs the solver aims to split the world into
	int solverSlabCount = 32;

	// The number of threads that run the physics, this is only read once
	int threadCount = static_cast<int>(std::thread::hardware_concurrency());

	// The gravity constant in the simulation
	float gravity = -19.81f;

	// The walls of the scene on the x and z axes (y is ignored)
	glm::vec3 boundsMin = glm::vec3(-10.0f, 0.0f, -30.0f);
	glm::vec3 boundsMax = glm::vec3(30.0f, 0.0f, 30.0f);
};
