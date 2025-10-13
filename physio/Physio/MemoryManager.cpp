#include "MemoryManager.h"
#include <cstdlib>
#include <stdexcept>

MemoryManager* MemoryManager::manager = nullptr;

MemoryManager::MemoryManager()
{
}

MemoryManager* MemoryManager::Get()
{
	if (manager == nullptr)
	{
		manager = new MemoryManager();
	}

	return manager;
}

void MemoryManager::Init(size_t totalAllocationBytes)
{
	size_t nRequestedBytes = totalAllocationBytes + sizeof(Header) + sizeof(Footer);
	Header* pHeader = (Header*)malloc(nRequestedBytes);
	if (pHeader == nullptr)
	{
		throw std::runtime_error("Memory manager failed to allocate enough bytes");
	}

	frontHeader = pHeader;
	frontHeader->size = totalAllocationBytes;
	frontHeader->isFree = true;
	frontHeader->next = nullptr;
	frontHeader->prev = nullptr;

	Footer* pFooter = (Footer*)((char*)pHeader + sizeof(Header) + totalAllocationBytes);
	pFooter->canary = CANARY_VALUE;
}

void* MemoryManager::Allocate(size_t bytes)
{
	Header* current = frontHeader;

	while (current != nullptr)
	{
		if (current->isFree && current->size >= bytes)
		{
			current->isFree = false;

			// this block can hold the new memory

			// check if it needs to be split
			// splitting will only be done if there is space for a new allocation block (include metadata)
			if (current->size - bytes > sizeof(Header) + sizeof(Footer))
			{
				// we need to create a new footer and header
				// then link up the current header and footer into these

				Footer* pNewFooter = (Footer*)((char*)current + sizeof(Header) + bytes);
				pNewFooter->canary = CANARY_VALUE;

				Header* pNewHeader = (Header*)((char*)pNewFooter + sizeof(Footer));
				pNewHeader->size = current->size - bytes - sizeof(Header) - sizeof(Footer);
				pNewHeader->isFree = true;
				pNewHeader->next = current->next;
				pNewHeader->prev = current;

				if (pNewHeader->next != nullptr)
				{
					pNewHeader->next->prev = pNewHeader;
				}

				current->next = pNewHeader;
				current->size = bytes;
			}

			return (char*)current + sizeof(Header);
		}

		current = current->next;
	}

	return nullptr;
}

void MemoryManager::Deallocate(void* ptr)
{
	if (ptr == nullptr)
	{
		return;
	}

	Header* pHeader = (Header*)((char*)ptr - sizeof(Header));
	pHeader->isFree = true;

	MergeBlock(pHeader);
}

size_t MemoryManager::GetBlockCount()
{
	size_t count = 1;
	Header* current = frontHeader;

	while (current->next != nullptr)
	{
		count++;
		current = current->next;
	}

	return count;
}

void MemoryManager::PrintBlocks()
{
	Header* current = frontHeader;
	int i = 0;

	while (current)
	{
		printf("Block %d: addr=%p, size=%zu, isFree=%d\n", i++, current, current->size, current->isFree);
		current = current->next;
	}
}

void MemoryManager::MergeBlock(Header* header)
{
	// check if block after is free
	Header* nextHeader = header->next;
	if (nextHeader != nullptr && nextHeader->isFree)
	{
		header->size += nextHeader->size + sizeof(Header) + sizeof(Footer);
		header->next = nextHeader->next;
	}

	// check if block before is free
	Header* prevHeader = header->prev;
	if (prevHeader != nullptr && prevHeader->isFree)
	{
		prevHeader->size += header->size + sizeof(Header) + sizeof(Footer);
		prevHeader->next = header->next;
	}
}
