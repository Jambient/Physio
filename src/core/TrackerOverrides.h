#pragma once
#include <cstdlib>

#ifdef MEMORY_TRACKING
void* operator new(std::size_t size);
void* operator new(std::size_t size, const char* file, int line, const char* func);

void operator delete(void* ptr) noexcept;

void operator delete(void* ptr, const char* file, int line, const char* func) noexcept;
#endif