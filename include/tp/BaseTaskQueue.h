#pragma once

#include "Task.h"
#include "common/FIFOPolicy.h"
#include "tp/BaseFIFOPolicy.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class BaseTaskQueue;
	using BaseTaskQueuePtr = std::shared_ptr<BaseTaskQueue>;

	enum TaskQueueType
	{
		NoType = 0,
		LockBased,
		LockFreeBased
	};

	class BaseTaskQueue
	{
	public:
		BaseTaskQueue(common::FIFOPolicy policy, size_t capacity) : m_policy(policy), m_capacity(capacity)
		{}
		virtual ~BaseTaskQueue() {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool erase(TaskID id) = 0;
		virtual bool empty() = 0;
		
		TaskQueueType getQueueType() const { return m_type; }
		//virtual TaskState getTaskState(TaskID id) = 0; //{	return TaskState::None;	}
		virtual std::optional<TaskState> getTaskStateOp(TaskID id) = 0;

		virtual void setTaskState(Task& task, TaskState state) {}
		virtual void setTaskStatePtr(Task* task, TaskState state) {}

		common::FIFOPolicy getPolicy() const { return m_policy; }
#ifdef _DEBUG
		size_t getMaxSize() const { return m_fifoPolicy->getMaxSize(); }
#endif

	protected:
		bool saveTaskStateToMap(TaskID taskId, TaskState state)	{ return false;	}

		TaskQueueType			m_type{ TaskQueueType::NoType };
		size_t					m_capacity{ 1 << 7 }; // 128 // 1 << 13 = 8192
		common::FIFOPolicy		m_policy{ common::FIFOPolicy::baselineFIFO };
		FifoPolicyPtr			m_fifoPolicy;
	};
}
