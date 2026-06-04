#include "tp/ThreadPool.h"

namespace tpool
{
	ThreadPool::ThreadPool(size_t thread_count)
	{
		for (size_t i = 0;i < thread_count; ++i)
		{
			m_threads.emplace_back(&ThreadPool::ThreadLoop, this);
		}
	}

	ThreadPool::~ThreadPool()
	{
		for (auto& thread : m_threads)
		{
			if (thread.joinable())
				thread.join();
		}
	}

	void ThreadPool::ThreadLoop()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		
	}

}// namespace tpool