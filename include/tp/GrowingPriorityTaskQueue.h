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
		size_t size() const override { return m_taskQueue.size(); }
		size_t size(uint8_t priority) const { return m_taskQueue.size(priority); }
		common::Milliseconds getPriorityOneQueueTimeMs() const { return m_taskQueue.getPriorityOneQueueTimeMs(); }
		bool empty() override;
		TimerPriorityQueuedTimeLaw getPriorityTimeLaw() const {	return m_taskQueue.getPriorityTimeLaw(); }

	private:
		GrowingPriorityTaskQueue() = delete;

		TimerPriorityQueue m_taskQueue;
	};
}
