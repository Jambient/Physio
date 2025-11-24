#include "ArenaResource.h"

ArenaResource::ArenaResource(void* buffer, size_t bufferSize)
{
	m_buffer = buffer;
	m_totalSize = bufferSize;
    m_ptr = m_buffer;
	m_upstream = std::pmr::get_default_resource();
}

void ArenaResource::reset() noexcept
{
    m_ptr = m_buffer;
}

void* ArenaResource::do_allocate(size_t bytes, size_t alignment)
{
    //size_t current = reinterpret_cast<size_t>(m_buffer + m_offset);
    //size_t aligned = alignUp(current, alignment);
    //size_t newOffset = aligned - reinterpret_cast<size_t>(m_buffer) + bytes;

    //// If the allocation fits in our arena
    //if (newOffset <= m_bufferSize)
    //{
    //    m_offset = newOffset;
    //    return reinterpret_cast<void*>(aligned);
    //}

    //// Otherwise, fall back to upstream
    //return m_upstream->allocate(bytes, alignment);

    void* res = std::align(alignment, bytes, m_ptr, m_sizeRemaining);
    if (res)
    {
        m_ptr = static_cast<std::byte*>(res) + bytes;
        m_sizeRemaining -= bytes;
        return res;
    }

    return m_upstream->allocate(bytes, alignment);
}

void ArenaResource::do_deallocate(void* ptr, size_t bytes, size_t alignment)
{
    if (!contains(ptr))
    {
        m_upstream->deallocate(ptr, bytes, alignment);
    }
}

bool ArenaResource::do_is_equal(const std::pmr::memory_resource& other) const noexcept
{
    return this == &other;
}

bool ArenaResource::contains(void* ptr) const
{
	return ptr >= m_buffer && ptr < static_cast<std::byte*>(m_buffer) + m_totalSize;
}
