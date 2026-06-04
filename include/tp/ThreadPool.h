#pragma once

#include <vector>
#include <thread>
#include <mutex>

namespace tpool
{
	class ThreadPool
	{
	public:
		explicit ThreadPool(size_t thread_count = std::thread::hardware_concurrency());
		~ThreadPool();

		size_t getThreadsCount() const { return m_threads.size(); }

	private:
		void ThreadLoop();

		std::vector<std::jthread>	m_threads;
		std::mutex					m_mutex;
	};
}