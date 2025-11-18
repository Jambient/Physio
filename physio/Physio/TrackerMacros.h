#pragma once

#include "TrackerOverrides.h"

#ifdef MEMORY_TRACKING
	#define new new(__FILE__, __LINE__, __func__)
#endif