#pragma once
#include <vector>
#include <queue>
#include <memory>
#include <thread>
#include <mutex>
#include <condition_variable>
#include <future>
#include <functional>
#include <stdexcept>

class ThreadPool
{
public:
	ThreadPool(int numThreads);
	~ThreadPool();

	template<class F, class... Args>
	auto enqueue(F&& f, Args&&... args);

private:
	void WorkerLoop();

	std::vector<std::thread> m_threads;
	std::queue<std::function<void()>> m_tasks;
	std::mutex m_queueMutex;
	std::condition_variable m_runCondition;
	bool m_stop;
};

template<class F, class... Args>
inline auto ThreadPool::enqueue(F&& f, Args&&... args)
{
	using returnType = typename std::invoke_result_t<F, Args...>;

	auto task = std::make_shared<std::packaged_task<returnType()>>(
		std::bind(std::forward<F>(f), std::forward<Args>(args)...)
	);

	std::future<returnType> future = task->get_future();

	{
		std::unique_lock<std::mutex> lock(m_queueMutex);

		if (m_stop)
		{
			throw std::runtime_error("Attempted to enqueue on stopped ThreadPool");
		}

		m_tasks.emplace([task]() { (*task)(); });
	}

	m_runCondition.notify_one();
	return future;
}
