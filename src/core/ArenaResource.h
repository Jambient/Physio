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
	bool contains(void* ptr) const;

private:
	void* m_buffer;
	void* m_ptr;
	size_t m_totalSize;
	size_t m_sizeRemaining;
	std::pmr::memory_resource* m_upstream;
};

