#include "ThreadPool.h"

#include "TrackerMacros.h"

ThreadPool::ThreadPool(int numThreads)
{
	m_stop = false;

	for (int i = 0; i < numThreads; i++)
	{
		m_threads.emplace_back(
			[this]
			{
				while (true)
				{
					std::function<void()> task;

					{
						std::unique_lock<std::mutex> lock(m_queueMutex);
						m_runCondition.wait(lock, [this]
						{
							return m_stop || !m_tasks.empty();
						});

						if (m_stop && m_tasks.empty())
							return;

						task = std::move(m_tasks.front());
						m_tasks.pop();
					}

					task();
				}
			});
	}
}

ThreadPool::~ThreadPool()
{
	{
		std::lock_guard<std::mutex> lock(m_queueMutex);
		m_stop = true;
	}

	m_runCondition.notify_all();

	for (std::thread& thread : m_threads)
	{
		thread.join();
	}
}
