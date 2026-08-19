#pragma once
#include "BaseTaskQueue.h"
#include "TimerPriorityQueue.h"
#include <queue>

namespace tpool
{
	class GrowingPriorityTaskQueue : public BaseTaskQueue
	{
	public:
		GrowingPriorityTaskQueue(common::Milliseconds priorityOneMaxQueueTimeMs,
			TimerPriorityQueuedTimeLaw queueTimeLaw = Linear,
			std::vector<common::Milliseconds> polynomeCoefs = std::vector<common::Milliseconds>())
			: m_taskQueue(priorityOneMaxQueueTimeMs, queueTimeLaw, polynomeCoefs)
		{
			m_type = TaskQueueType::GrowingPriorityQueue;
		}
		~GrowingPriorityTaskQueue() override;

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		bool erase(TaskID id) override;
		size_t getSize() const override { return m_taskQueue.size(); }
		common::Milliseconds getPriorityOneQueueTimeMs() const { return m_taskQueue.getPriorityOneQueueTimeMs(); }

	private:
		GrowingPriorityTaskQueue() = delete;
		bool empty();

		TimerPriorityQueue m_taskQueue;
	};
}
