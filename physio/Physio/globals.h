#pragma once
#include <cstdint>
#include <math.h>

#define minX -10.0f
#define maxX 30.0f
#define minZ -30.0f
#define maxZ 30.0f

#define MAX_OBJECTS 12000
#define REFRESH_RATE 16

#define RAND_RANGE(min, max) (min + static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * (max - min))

typedef uint16_t Entity;

// gravity - change it and see what happens (usually negative!)
const float gravity = -19.81f;

//void* operator new (size_t size);
//void operator delete (void* pMem);