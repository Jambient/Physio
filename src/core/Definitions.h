#pragma once
#include <cstdint>
#include <math.h>

#define MAX_OBJECTS 10000

#define RAND_RANGE(min, max) (min + static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * (max - min))

typedef uint32_t Entity;