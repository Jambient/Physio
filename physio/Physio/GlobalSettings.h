#pragma once
#include <cstdint>

namespace GlobalSettings
{
	////---- Physics Global Settings ----////

	// The cell size for each cell in the uniform grid
	extern float PhysicsGridSize;

	// The dampening factor for resolution calculations
	extern float PhysicsDampening;

	// The coefficient of restitution for resolution calculations
	extern float PhysicsRestitution;

	// Amount of times the velocity resolution will be run per object
	extern uint8_t PhysicsVelocityIterations;

	// Amount of times the position resolution will be run per object
	extern uint8_t PhysicsPositionIterations;
	
	// The percentage of the penetration depth that will be fixed
	extern float PhysicsPositionCorrection;

	// The maximum collisions allowed for a single object
	extern int PhysicsMaxCollisionCount;

	extern int BuildCollisionsThreadCount;

	extern int ProcessChunksThreadCount;

	extern float PhysicsGravity;

	////---- ImGui Global Settings ----////

	extern uint8_t PhysicsVelocityIterationsMinimum;
	extern uint8_t PhysicsVelocityIterationsMaximum;

	extern uint8_t PhysicsPositionIterationsMinimum;
	extern uint8_t PhysicsPositionIterationsMaximum;

	////---- Rendering Settings ----////

	extern bool CellIndexColouring;
	extern bool RenderWalls;
}