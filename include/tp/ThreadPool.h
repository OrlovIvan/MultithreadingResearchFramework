#pragma once

#include <vector>
#include <thread>
#include <mutex>
#include "Task.h"
#include "BaseTaskQueue.h"

namespace tpool
{
	struct ThreadPoolSettings
	{
		size_t threadCount{ std::thread::hardware_concurrency() };
		TaskQueueType queueType{ TaskQueueType::SimplePriorityQueue };
	};

	class ThreadPool
	{
		public:
			explicit ThreadPool(ThreadPoolSettings settings = ThreadPoolSettings());
			~ThreadPool();

			size_t getThreadsCount() const { return m_threads.size(); }
			const ThreadPoolSettings getSettings() const { return m_settings; }
			const TaskQueueType getQueueType() const;
			const uint32_t getQueueSize() const { return (*m_taskQueue)->getSize(); }

			void submit(Task task);

		private:
			void ThreadLoop();

			std::vector<std::jthread>			m_threads;
			std::mutex							m_mutex;
			ThreadPoolSettings					m_settings;
			std::unique_ptr<BaseTaskQueue*>		m_taskQueue;
	};
}
