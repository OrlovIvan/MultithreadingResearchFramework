#include "tp/ThreadPool.h"
#include "../include/tp/SimplePriorityTaskQueue.h"
#include "../include/tp/GrowingPriorityTaskQueue.h"

namespace tpool
{
	ThreadPool::ThreadPool(ThreadPoolSettings settings) : m_settings(settings)
	{
		for (size_t i = 0;i < settings.threadCount; ++i)
		{
			m_threads.emplace_back(&ThreadPool::ThreadLoop, this);
		}

		switch (settings.queueType)
		{
		case TaskQueueType::SimplePriorityQueue:
			m_taskQueue = std::make_unique<BaseTaskQueue*>(new SimplePriorityTaskQueue());
			break;
		case TaskQueueType::GrowingPriorityQueue:
			m_taskQueue = std::make_unique<BaseTaskQueue*>(new GrowingPriorityTaskQueue());
			break;
		case TaskQueueType::SPSC:
			// TODO:
			break;
		case TaskQueueType::MPMC:
			// TODO:
			break;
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

	void ThreadPool::submit(Task task)
	{
		(*m_taskQueue)->push(task);
	}

	void ThreadPool::ThreadLoop()
	{
		std::lock_guard<std::mutex> lock(m_mutex);
		
	}

	const TaskQueueType ThreadPool::getQueueType() const
	{
		if (m_taskQueue != nullptr)
			return (*m_taskQueue)->getQueueType();
		return TaskQueueType::Error;
	}

}// namespace tpool
