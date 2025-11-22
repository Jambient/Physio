#include "GlobalValues.h"
#include <thread>

namespace GlobalValues
{
	namespace Physics
	{
		float GridSize = 4.0f;
		float Dampening = 0.9f;
		float Restitution = 0.1f;
		int VelocityIterations = 3;
		int PositionIterations = 2;
		float PositionCorrection = 0.2f;
		int MaxPerObjectCollisions = 50;
		int BuildCollisionsThreads = std::thread::hardware_concurrency();
		int ProcessChunksThreads = std::thread::hardware_concurrency();
		float Gravity = -19.81f;
	}

	namespace Rendering
	{
		bool GridCellColouring = false;
		bool ShowWalls = false;
	}

	namespace Debug
	{
		size_t CollisionCount = 0;
		int DuplicateCount = 0;
		std::unordered_set<uint64_t> Duplicates;
	}

	namespace SceneBounds
	{
		Vec3 Min = Vec3(-10.0f, 0.0f, -30.0f);
		Vec3 Max = Vec3(30.0f, 0.0f, 30.0f);
	}

#ifdef MEMORY_TRACKING
	namespace MemoryTracking
	{
		std::vector<std::pair<std::string, size_t>> SortedAllocationTotals;
	}
#endif
}