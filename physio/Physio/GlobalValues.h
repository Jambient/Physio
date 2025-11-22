#pragma once
#include <cstdint>
#include <unordered_set>
#include <string>
#include "Vec3.h"

namespace GlobalValues
{
	namespace Physics
	{
		// The cell size for each cell in the uniform grid
		extern float GridSize;

		// The dampening factor for resolution calculations
		extern float Dampening;

		// The coefficient of restitution for resolution calculations
		extern float Restitution;

		// Amount of times the velocity resolution will be run per object
		extern int VelocityIterations;

		// Amount of times the position resolution will be run per object
		extern int PositionIterations;

		// The percentage of the penetration depth that will be fixed
		extern float PositionCorrection;

		// The maximum collisions allowed for a single object
		extern int MaxPerObjectCollisions;

		// The number of threads allocated for building collisions
		extern int BuildCollisionsThreads;

		// The number of threads allocated for processing chunks
		extern int ProcessChunksThreads;

		// The gravity constant in the simulation
		extern float Gravity;
	}

	namespace Rendering
	{
		extern bool GridCellColouring;
		extern bool ShowWalls;
	}

	namespace Debug
	{
		extern size_t CollisionCount;
		extern int DuplicateCount;
		extern std::unordered_set<uint64_t> Duplicates;
	}

	namespace SceneBounds
	{
		extern Vec3 Min;
		extern Vec3 Max;
	}

#ifdef MEMORY_TRACKING
	namespace MemoryTracking
	{
		extern std::vector<std::pair<std::string, size_t>> SortedAllocationTotals;
	}
#endif
}