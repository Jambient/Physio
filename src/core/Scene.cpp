#include "Scene.h"
#include <algorithm>
#include <random>
#include "World.h"

#include "TrackerMacros.h"

void SpawnSpheres(World& world, int sphereCount, uint32_t seed)
{
	std::mt19937 rng(seed);

	// scale y level spawning limits with sphere count so they are not too packed
	const float spawnHeight = std::max(10.0f, 10.0f * sphereCount / 10000.0f);

	std::uniform_real_distribution<float> spawnX(-5.0f, 25.0f);
	std::uniform_real_distribution<float> spawnY(5.0f, 5.0f + spawnHeight);
	std::uniform_real_distribution<float> spawnZ(-5.0f, 25.0f);
	std::uniform_real_distribution<float> spawnVelocityX(-1.0f, 1.0f);

	for (int i = 0; i < sphereCount; i++)
	{
		const float x = spawnX(rng);
		const float y = spawnY(rng);
		const float z = spawnZ(rng);

		Vec3 position = Vec3(x, y, z);
		float radius = 0.5f;
		Vec3 velocity = Vec3(spawnVelocityX(rng), 0.0f, 0.0f);
		Vec3 color = Vec3(0.1f, 0.1f, 1.0f);

		world.CreateEntity(position, radius, velocity, color);
	}
}
