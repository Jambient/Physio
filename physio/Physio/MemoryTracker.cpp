#ifdef MEMORY_TRACKING
#include "MemoryTracker.h"
#include <iostream>
#include <vector>
#include <algorithm>
#include "GlobalValues.h"

MemoryTracker& MemoryTracker::Get()
{
	static MemoryTracker instance;
	return instance;
}

void* MemoryTracker::GetPayloadFromHeader(MTHeader* header)
{
	return (void*)((char*)header + sizeof(MTHeader));
}

MTHeader* MemoryTracker::GetHeaderFromPayload(void* ptr)
{
	return (MTHeader*)((char*)ptr - sizeof(MTHeader));
}

MTFooter* MemoryTracker::GetFooterFromHeader(MTHeader* header)
{
	return (MTFooter*)((char*)header + sizeof(MTHeader) + header->size);
}

void MemoryTracker::AddAllocation(MTHeader* header)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	header->next = m_front;
	header->prev = nullptr;

	if (m_front) m_front->prev = header;
	m_front = header;

	MTFooter* footer = GetFooterFromHeader(header);
	footer->canary = CANARY_VALUE;

	m_allocations++;
	m_totalSize += header->size;
}

void MemoryTracker::RemoveAllocation(MTHeader* header)
{
	std::lock_guard<std::mutex> lock(m_mutex);

	if (header->prev)
	{
		header->prev->next = header->next;
	}
	else
	{
		m_front = header->next;
	}

	if (header->next)
	{
		header->next->prev = header->prev;
	}

	MTFooter* footer = GetFooterFromHeader(header);
	if (footer->canary != CANARY_VALUE)
	{
		std::cout << "======= Invalid canary value found =======\n";

		OutputHeaderData(header);
	}

	m_allocations--;
	m_totalSize -= header->size;
}

void MemoryTracker::OutputHeap()
{
	MTHeader* current = m_front;

	while (current != nullptr)
	{
		OutputHeaderData(current);

		current = current->next;
	}
}

void MemoryTracker::OutputHeaderData(MTHeader* header)
{
	std::cout << "[" << GetPayloadFromHeader(header) << "]"
		<< " size=" << header->size
		<< " | " << header->file << ":" << header->line
		<< " function=" << header->func
		<< "\n\n";
}

void MemoryTracker::CalculateTopAllocations()
{
	std::map<std::string, size_t> fileTotals;

	MTHeader* current = m_front;
	while (current != nullptr)
	{
		const char* file = current->file ? current->file : "(unknown)";
		fileTotals[file] += current->size;
		current = current->next;
	}

	std::vector<std::pair<std::string, size_t>> sortedFiles(fileTotals.begin(), fileTotals.end());

	std::sort(sortedFiles.begin(), sortedFiles.end(),
		[](const auto& a, const auto& b) { return a.second > b.second; });

	GlobalValues::MemoryTracking::SortedAllocationTotals.swap(sortedFiles);
}

void MemoryTracker::WalkTheHeap()
{
	std::cout << "\nWalking the heap...\n";

	MTHeader* current = m_front;
	int invalidCount = 0;

	while (current != nullptr)
	{
		MTFooter* footer = GetFooterFromHeader(current);
		if (footer->canary != CANARY_VALUE)
		{
			std::cout << "======= Invalid canary value found =======\n";
			invalidCount++;

			OutputHeaderData(current);
		}

		current = current->next;
	}

	if (invalidCount == 0)
	{
		std::cout << "No invalid canary values found\n";
	}
	else
	{
		std::cout << invalidCount << " invalid canary value(s) found\n";
	}
}

MemoryTracker::MemoryTracker()
{
	m_front = nullptr;
	m_allocations = 0;
	m_totalSize = 0;
}

MemoryTracker::~MemoryTracker()
{
	if (m_front != nullptr)
	{
		std::cout << "\n========== Memory leaks detected ==========\n" << std::endl;
		OutputHeap();
		std::cout << "===========================================\n" << std::endl;
	}
}
#endif