#pragma once
#include <cstdint>
#include <thread>
#include <mutex>

#define CANARY_VALUE 0xDE

struct Header
{
	size_t size;
	bool isFree;
	Header* next;
	Header* prev;
};

struct Footer
{
	uint8_t canary;
};

class MemoryManager
{
public:
	MemoryManager(MemoryManager& other) = delete;
	void operator=(const MemoryManager&) = delete;

	static MemoryManager& Get();
	void Destroy();

public:
	bool Init(size_t totalAllocationBytes);

	void* Allocate(size_t bytes);
	void Deallocate(void* ptr);

	size_t GetBlockCount();
	void PrintBlocks();
	size_t GetUsedSize();

private:
	void MergeBlock(Header* header);

private:
	MemoryManager();

	Footer* GetFooterFromHeader(Header* header);
	void* GetPayloadFromHeader(Header* header);
	Header* GetHeaderFromPayload(void* payload);
	bool IsPointerInRegion(char* ptr) const;

private:
	char* m_alloc;
	size_t m_regionSize;
	Header* m_front;
	std::mutex m_mutex;

public:
	static constexpr size_t DEFAULT_SIZE = 1024 * 1024 * 100;
};