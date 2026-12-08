#pragma once

#include "Task.h"
#include "common/FIFOPolicy.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class BaseTaskQueue;
	using BaseTaskQueuePtr = std::shared_ptr<BaseTaskQueue>;

	enum TaskQueueType
	{
		Error = 0,
		SimplePriorityQueue,
		GrowingPriorityQueue,
		SPSC,
		MPMC
	};

	class BaseTaskQueueOld
	{
	public:
		BaseTaskQueueOld() = default;
		virtual ~BaseTaskQueueOld() {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool erase(TaskID id) = 0;
		virtual bool empty() = 0;

		TaskQueueType getQueueType() const { return m_type; }
		virtual TaskState getTaskState(TaskID id) = 0; //{	return TaskState::None;	}

		virtual void setTaskState(Task& task, TaskState state) {}

	protected:
		bool saveTaskStateToMap(TaskID taskId, TaskState state) { return false; }

		TaskQueueType	m_type{ TaskQueueType::Error };
	};

	enum TaskQueueType2
	{
		NoType = 0,
		LockBased,
		LockFreeBased
	};

	class BaseTaskQueue
	{
	public:
		BaseTaskQueue(common::FIFOPolicy policy) : m_policy(policy)
		{}
		virtual ~BaseTaskQueue() {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool erase(TaskID id) = 0;
		virtual bool empty() = 0;
		
		TaskQueueType getQueueType() const { return m_type; }
		TaskQueueType2 getQueueType2() const { return m_type2; }
		virtual TaskState getTaskState(TaskID id) = 0; //{	return TaskState::None;	}

		virtual void setTaskState(Task& task, TaskState state) {}
		virtual void setTaskStatePtr(Task* task, TaskState state) {}

		common::FIFOPolicy getPolicy() const { return m_policy; }

	protected:
		bool saveTaskStateToMap(TaskID taskId, TaskState state)	{ return false;	}

		TaskQueueType	m_type{ TaskQueueType::Error };
		TaskQueueType2	m_type2{ TaskQueueType2::NoType };
		common::FIFOPolicy		m_policy{ common::FIFOPolicy::baselineFIFO };
	};
}
