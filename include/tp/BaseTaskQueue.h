#pragma once

#include "Task.h"
#include <optional>
#include <mutex>

namespace tpool
{
	enum TaskQueueType
	{
		Error = 0,
		SimplePriorityQueue,
		GrowingPriorityQueue,
		SPSC,
		MPMC
	};

	class BaseTaskQueue
	{
	public:
		BaseTaskQueue() = default;
		virtual ~BaseTaskQueue() {};

		virtual bool push(Task) = 0;
		virtual std::optional<Task> pop() = 0;
		TaskQueueType getQueueType() const { return m_type; }
		virtual uint32_t getSize() const = 0;

	protected:
		std::mutex		m_mutex;
		TaskQueueType	m_type{ TaskQueueType::Error };
	};
}
