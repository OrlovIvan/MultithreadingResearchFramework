#pragma once
#include "MutexBasedQueue.h"
#include <queue>

namespace tpool
{
	class SimplePriorityTaskQueue : public MutexBasedQueue
	{
	public:
		SimplePriorityTaskQueue()
		{
			m_type = TaskQueueType::SimplePriorityQueue;
		}
		~SimplePriorityTaskQueue() override;

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		bool erase(TaskID id) override;
		size_t getSize() const override { return m_taskQueue.size(); }
		bool empty() override;

	private:

		std::priority_queue<Task> m_taskQueue;
	};
}
