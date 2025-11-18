#include "ThreadPool.h"

#include "TrackerMacros.h"

ThreadPool::ThreadPool(int numThreads)
{
	stop = false;

	for (int i = 0; i < numThreads; i++)
	{
		threads.emplace_back(
			[this]
			{
				while (true)
				{
					std::function<void()> task;

					{
						std::unique_lock<std::mutex> lock(queueMutex);
						runCondition.wait(lock, [this]
						{
							return stop || !tasks.empty();
						});

						if (stop && tasks.empty())
							return;

						task = std::move(tasks.front());
						tasks.pop();
					}

					task();
				}
			});
	}
}

ThreadPool::~ThreadPool()
{
	{
		std::lock_guard<std::mutex> lock(queueMutex);
		stop = true;
	}

	runCondition.notify_all();

	for (std::thread& thread : threads)
	{
		thread.join();
	}
}
