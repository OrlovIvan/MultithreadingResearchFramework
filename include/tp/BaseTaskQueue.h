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

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t getSize() const = 0;
		virtual bool erase(TaskID id) = 0;
		virtual bool empty() = 0;
		
		TaskQueueType getQueueType() const { return m_type; }
		virtual TaskState getTaskState(TaskID id) = 0; //{	return TaskState::None;	}

		virtual void setTaskState(Task& task, TaskState state) {}

	protected:
		bool saveTaskStateToMap(TaskID taskId, TaskState state)	{ return false;	}

		TaskQueueType	m_type{ TaskQueueType::Error };
	};
}
