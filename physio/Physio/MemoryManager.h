#pragma once
#include <cstdint>

#define CANARY_VALUE 15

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

	static MemoryManager* Get();
	static void Destroy();

public:
	void Init(size_t totalAllocationBytes);
	bool HasInit();

	void* Allocate(size_t bytes);
	void Deallocate(void* ptr);

	size_t GetBlockCount();
	void PrintBlocks();
	size_t GetUsedSize();

private:
	void MergeBlock(Header* header);

protected:
	MemoryManager();

	static MemoryManager* manager;
	static Header* frontHeader;

public:
	static constexpr size_t DEFAULT_SIZE = 1024 * 1024 * 20;
};