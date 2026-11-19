#pragma once
#include <cstdint>

class World;

// Spawns spheres at random positions above the floor
void SpawnSpheres(World& world, int sphereCount, uint32_t seed);
