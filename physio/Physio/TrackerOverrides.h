#pragma once

#include <cstdlib>
#include <new>
#include <cstring>

#ifdef new
	#undef new
	#define MEMORY_TRACKING__UNDEF_NEW 1
#endif

#ifdef MEMORY_TRACKING

void* operator new(size_t size, const char* file, int line, const char* func);

void* operator new(size_t size);

void operator delete(void* ptr) noexcept;

#endif // MEMORY_TRACKING


// If we undef'd new at the top, restore nothing here. The include that wants macro
// substitution will re-define new after this header.
#ifdef MEMORY_TRACKING__UNDEF_NEW
#undef MEMORY_TRACKING__UNDEF_NEW
// Do not redefine 'new' here — instrumentation header will do that.
#endif