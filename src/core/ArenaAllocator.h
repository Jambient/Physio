#pragma once
#include <vector>

class ArenaAllocator
{
public:
	ArenaAllocator(size_t blockSize)
	{
		m_blockSize = blockSize;
		CreateNewBlock();
	}

	void* Allocate(size_t size, size_t alignment)
	{
		void* res = std::align(alignment, size, m_ptr, m_remaining);
		if (res)
		{
			m_ptr = static_cast<std::byte*>(res) + m_blockSize;
			m_remaining -= m_blockSize;
			return res;
		}

		// if allocation failed
		CreateNewBlock();
		return Allocate(size, alignment);
	}

	void Reset()
	{
		for (void* block : m_blocks)
		{
			free(block);
		}
		m_blocks.clear();
		CreateNewBlock();
	}

private:
	void CreateNewBlock()
	{
		void* blockPtr = malloc(m_blockSize);
		m_blocks.push_back(blockPtr);
		m_ptr = blockPtr;
		m_remaining = m_blockSize;
	}

private:
	std::vector<void*> m_blocks;
	void* m_ptr;
	size_t m_blockSize;
	size_t m_remaining;
};
