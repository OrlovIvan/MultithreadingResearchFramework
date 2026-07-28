#pragma once
#include "BaseTaskQueue.h"
#include "TimerPriorityQueue.h"
#include <queue>

namespace tpool
{
	class GrowingPriorityTaskQueue : public BaseTaskQueue
	{
	public:
		GrowingPriorityTaskQueue()
		{
			m_type = TaskQueueType::GrowingPriorityQueue;
		}
		~GrowingPriorityTaskQueue() override;

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		bool erase(TaskID id) override;
		size_t getSize() const override { return m_taskQueue.size(); }

	private:
		bool empty();

		TimerPriorityQueue m_taskQueue;
	};
}
