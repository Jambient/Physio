#ifdef MEMORY_TRACKING
#pragma once
#include <mutex>
#include <map>
#include <string>
#include <vector>

#define CANARY_VALUE 0xDEADC0DE

struct MTHeader
{
	MTHeader* next;
	MTHeader* prev;

	size_t size;
	const char* file;
	int line;
	const char* func;
};

struct MTFooter
{
	unsigned int canary;
};

class MemoryTracker
{
public:
	static MemoryTracker& Get();
	static void* GetPayloadFromHeader(MTHeader* header);
	static MTHeader* GetHeaderFromPayload(void* ptr);
	static MTFooter* GetFooterFromHeader(MTHeader* header);

	void AddAllocation(MTHeader* header);
	void RemoveAllocation(MTHeader* header);
	int GetAllocationCount() { return m_allocations; }
	size_t GetAllocationSize() { return m_totalSize; }

	void OutputHeap();
	void OutputHeaderData(MTHeader* header);
	void CalculateTopAllocations();
	const std::vector<std::pair<std::string, size_t>>& GetTopAllocations() const { return m_topAllocations; }
	void WalkTheHeap();

private:
	MemoryTracker();
	~MemoryTracker();

	MTHeader* m_front;
	std::mutex m_mutex;
	int m_allocations;
	size_t m_totalSize;
	std::vector<std::pair<std::string, size_t>> m_topAllocations;
};
#endif