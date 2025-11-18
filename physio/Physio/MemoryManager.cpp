#include "MemoryManager.h"
#include <cstdlib>
#include <stdexcept>
#include <string>
#include <iostream>
#include <cstddef>

MemoryManager::MemoryManager()
{
	m_alloc = nullptr;
	m_front = nullptr;
	m_regionSize = 0;

	Init(DEFAULT_SIZE);
}

Footer* MemoryManager::GetFooterFromHeader(Header* header)
{
	return (Footer*)((char*)header + sizeof(Header) + header->size);
}

void* MemoryManager::GetPayloadFromHeader(Header* header)
{
	return (char*)header + sizeof(Header);
}

Header* MemoryManager::GetHeaderFromPayload(void* payload)
{
	return (Header*)((char*)payload - sizeof(Header));
}

bool MemoryManager::IsPointerInRegion(char* ptr) const
{
	return m_alloc && ptr >= m_alloc && ptr < (m_alloc + (ptrdiff_t)m_regionSize);
}

MemoryManager& MemoryManager::Get()
{
	static MemoryManager instance;
	return instance;
}

bool MemoryManager::Init(size_t totalAllocationBytes)
{
	if (m_alloc) return false;

	m_regionSize = totalAllocationBytes + sizeof(Header) + sizeof(Footer);
	m_alloc = (char*)malloc(m_regionSize);

	if (!m_alloc) return false;

	m_front = (Header*)m_alloc;
	m_front->size = totalAllocationBytes;
	m_front->isFree = true;
	m_front->next = nullptr;
	m_front->prev = nullptr;

	Footer* pFooter = GetFooterFromHeader(m_front);
	pFooter->canary = CANARY_VALUE;

	return true;
}

void MemoryManager::Destroy()
{
	/*if (manager == nullptr) return;

	size_t usedSize = Get()->GetUsedSize();
	if (usedSize > 0)
	{
		std::cerr << "Memory Manager cleanup failed: " << usedSize << " bytes of non cleaned-up memory found.";
		throw std::runtime_error("Memory manager failed clean-up");
	}

	if (frontHeader != nullptr)
	{
		free(frontHeader);
		frontHeader = nullptr;
	}

	free(manager);
	manager = nullptr;*/

	if (m_alloc)
	{
		free(m_alloc);
		m_alloc = nullptr;
		m_front = nullptr;
		m_regionSize = 0;
	}
}

void* MemoryManager::Allocate(size_t bytes)
{
	std::lock_guard<std::mutex> lock(m_mutex);

	if (!m_alloc)
	{
		throw std::runtime_error("Memory Manager must be initialized before attempting to allocate memory");
	}

	Header* current = m_front;

	while (current != nullptr)
	{
		if (current->isFree && current->size >= bytes)
		{
			// this block can hold the new memory
			float remaining = current->size - bytes;

			// check if it needs to be split
			// splitting will only be done if there is space for a new allocation block (include metadata)
			if (remaining > sizeof(Header) + sizeof(Footer))
			{
				// we need to create a new footer and header
				// then link up the current header and footer into these
				current->size = bytes;
				Footer* currentFooter = GetFooterFromHeader(current);
				currentFooter->canary = CANARY_VALUE;

				Header* newHeader = (Header*)((char*)currentFooter + sizeof(Footer));
				newHeader->size = remaining - sizeof(Header) - sizeof(Footer);
				newHeader->isFree = true;
				newHeader->next = current->next;
				newHeader->prev = current;

				if (newHeader->next != nullptr)
				{
					newHeader->next->prev = newHeader;
				}
				current->next = newHeader;

				Footer* newFooter = GetFooterFromHeader(newHeader);
				newFooter->canary = CANARY_VALUE;
			}
			else
			{
				Footer* currentFooter = GetFooterFromHeader(current);
				currentFooter->canary = CANARY_VALUE;
			}

			current->isFree = false;
			return GetPayloadFromHeader(current);
		}

		current = current->next;
	}

	return nullptr;
}

void MemoryManager::Deallocate(void* ptr)
{
	std::lock_guard<std::mutex> lock(m_mutex);

	if (ptr == nullptr) return;
	if (m_alloc == nullptr)
	{
		throw std::runtime_error("Memory Manager must be initialized before attempting to de-allocate memory");
	}

	Header* header = GetHeaderFromPayload(ptr);
	if (!IsPointerInRegion((char*)header))
	{
		throw std::runtime_error("Memory Manager cannot deallocate outside allocated region");
	}

	Footer* footer = GetFooterFromHeader(header);
	if (footer->canary != CANARY_VALUE)
	{
		throw std::runtime_error("Something has gone horribly wrong. CANARY VALUE MISMATCH");
	}

	header->isFree = true;
	if (header->next && header->next->isFree)
	{
		Header* next = header->next;
		// remove next from list
		header->size += sizeof(Header) + sizeof(Footer) + next->size;
		header->next = next->next;
		if (header->next) header->next->prev = header;
		// rewrite footer for the new bigger block below
	}


	// try to merge with prev
	if (header->prev && header->prev->isFree)
	{
		Header* prev = header->prev;
		prev->size += sizeof(Header) + sizeof(Footer) + header->size;
		prev->next = header->next;
		if (prev->next) prev->next->prev = prev;
		// set h to prev to rewrite footer for the merged block
		header = prev;
	}

	Footer* newFooter = GetFooterFromHeader(header);
	newFooter->canary = CANARY_VALUE;
}

size_t MemoryManager::GetBlockCount()
{
	size_t count = 0;
	Header* current = m_front;

	while (current != nullptr)
	{
		count++;
		current = current->next;
	}

	return count;
}

void MemoryManager::PrintBlocks()
{
	Header* current = m_front;
	int i = 0;

	while (current != nullptr)
	{
		printf("Block %d: addr=%p, size=%zu, isFree=%d\n", i++, current, current->size, current->isFree);
		current = current->next;
	}
}

size_t MemoryManager::GetUsedSize()
{
	Header* current = m_front;
	size_t used = 0;

	while (current != nullptr)
	{
		if (!current->isFree)
		{
			used += current->size;
		}
		current = current->next;
	}

	return used;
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
