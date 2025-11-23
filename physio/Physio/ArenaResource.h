#pragma once
#include <memory_resource>

class ArenaResource : public std::pmr::memory_resource
{
public:
	ArenaResource(void* buffer, size_t size);

	void reset() noexcept;

protected:
	void* do_allocate(size_t bytes, size_t alignment) override;
	void do_deallocate(void* ptr, size_t bytes, size_t alignment) override;
	bool do_is_equal(const std::pmr::memory_resource& other) const noexcept override;

private:
	bool contains(void* ptr) const noexcept;
	static size_t alignUp(size_t ptr, size_t alignment);

private:
	char* m_buffer;
	size_t m_bufferSize;
	size_t m_offset;
	std::pmr::memory_resource* m_upstream;
};

