#include "GlobalSettings.h"
#include <thread>

namespace GlobalSettings
{
	////---- Physics Global Settings ----////

	float PhysicsGridSize = 4.0f;
	float PhysicsDampening = 0.9f;
	float PhysicsRestitution = 0.1f;
	uint8_t PhysicsVelocityIterations = 3;
	uint8_t PhysicsPositionIterations = 2;
	float PhysicsPositionCorrection = 0.2f;
	int PhysicsMaxCollisionCount = 50;
	int BuildCollisionsThreadCount = std::thread::hardware_concurrency();
	int ProcessChunksThreadCount = std::thread::hardware_concurrency();
	float PhysicsGravity = -19.81f;

	////---- ImGui Global Settings ----////

	uint8_t PhysicsVelocityIterationsMinimum = 1;
	uint8_t PhysicsVelocityIterationsMaximum = 20;

	uint8_t PhysicsPositionIterationsMinimum = 0;
	uint8_t PhysicsPositionIterationsMaximum = 20;

	////---- Rendering Settings ----////
	bool CellIndexColouring = false;
	bool RenderWalls = false;
}