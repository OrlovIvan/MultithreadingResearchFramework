#pragma once
#include "MutexBasedQueue.h"
#include "TimerPriorityQueue.h"
#include <queue>

namespace tpool
{
	class GrowingPriorityTaskQueue : public MutexBasedQueue
	{
	public:
		GrowingPriorityTaskQueue(common::Milliseconds priorityOneMaxQueueTimeMs,
			TimerPriorityQueuedTimeLaw queueTimeLaw = Linear,
			PolynomeCoefficients polynomeCoefs = PolynomeCoefficients())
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
		bool empty() override;

	private:
		GrowingPriorityTaskQueue() = delete;

		TimerPriorityQueue m_taskQueue;
	};
}
