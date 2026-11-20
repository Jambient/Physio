#include "TrackerOverrides.h"
#include "MemoryTracker.h"

#ifdef MEMORY_TRACKING
inline const char* GetFileName(const char* path)
{
	if (!path) return "(unknown)";

	const char* filename = strrchr(path, '\\');

	if (filename)
		return filename + 1;
	else
		return path;
}

void* NewAllocation(size_t size, const char* file = "(unknown)", int line = 0, const char* func = "(unknown)")
{
	size_t allocationSize = size + sizeof(MTHeader) + sizeof(MTFooter);
	MTHeader* header = (MTHeader*)malloc(allocationSize);
	if (header == nullptr) throw std::bad_alloc();

	header->size = size;
	header->file = GetFileName(file);
	header->line = line;
	header->func = func;

	MemoryTracker::Get().AddAllocation(header);

	return MemoryTracker::GetPayloadFromHeader(header);
}

void* operator new(std::size_t size)
{
	return NewAllocation(size);
}

void* operator new(std::size_t size, const char* file, int line, const char* func)
{
	return NewAllocation(size, file, line, func);
}

void operator delete(void* ptr) noexcept
{
	if (!ptr) return;

	MTHeader* header = MemoryTracker::GetHeaderFromPayload(ptr);
	MemoryTracker::Get().RemoveAllocation(header);

	free(header);
}

void operator delete(void* ptr, const char*, int, const char*) noexcept
{
	::operator delete(ptr);
}
#endif // MEMORY_TRACKING