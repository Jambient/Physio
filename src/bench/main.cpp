#include <chrono>
#include <cstdlib>
#include <iostream>
#include <memory>

#include "World.h"

int main()
{
	const int stepCount = 600;
	const float deltaTime = 1.0f / 60.0f;

	srand(1);

	auto world = std::make_unique<World>();
	for (int i = 0; i < MAX_OBJECTS; i++)
	{
		Vec3 position = Vec3(
			RAND_RANGE(-5.0f, 25.0f),
			RAND_RANGE(5.0f, 15.0f),
			RAND_RANGE(-5.0f, 25.0f)
		);
		Vec3 velocity = Vec3(RAND_RANGE(-1.0f, 1.0f), 0.0f, 0.0f);

		world->CreateEntity(position, 0.5f, velocity, Vec3(0.1f, 0.1f, 1.0f));
	}

	const auto start = std::chrono::steady_clock::now();
	for (int step = 0; step < stepCount; step++)
	{
		world->Update(deltaTime);
	}
	const std::chrono::duration<double, std::milli> elapsed = std::chrono::steady_clock::now() - start;

	std::cout << "Sphere Count: " << MAX_OBJECTS << "\n";
	std::cout << "Step Count: " << stepCount << "\n";
	std::cout << "Total Time (ms): " << elapsed.count() << "\n";
	std::cout << "Time Per Step (ms): " << elapsed.count() / stepCount << "\n";

	return 0;
}
