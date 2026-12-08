#pragma once

#include "BaseTaskQueue.h"
#include "BaseFIFOBuffer.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class LockFreeBasedQueue : public BaseTaskQueue
	{
	public:
		LockFreeBasedQueue(common::FIFOPolicy policy);
		~LockFreeBasedQueue() override {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_fifoPolicy->size(); }
		bool empty() override { return m_fifoPolicy->empty(); }

		bool erase(TaskID id) override
		{
			return saveTaskStateToMap(id, TaskState::Cancelled); // make this task a Cancelled state to not run it after pop()
		}

		TaskState getTaskState(TaskID id) override
		{
			auto iter = m_taskState.find(id);
			if (iter != m_taskState.end())
				return iter->second;
			return TaskState::None;
		}

		void setTaskState(Task& task, TaskState state) override
		{
			task.setTaskState(state, {});
			m_taskState[task.getTaskId()] = state;
		}

		void setTaskStatePtr(Task* task, TaskState state) override
		{
			task->setTaskState(state, {});
			m_taskState[task->getTaskId()] = state;
		}

	private:
		LockFreeBasedQueue() = delete;

		bool saveTaskStateToMap(TaskID taskId, TaskState state)
		{
			if (auto iter = m_taskState.find(taskId); iter != m_taskState.end())
			{
				iter->second = state;
				return true;
			}
			return false;
		}

		size_t									m_capacity{ 1 << 7 }; // 32 // 1 << 13 = 8192
		FifoPolicyPtr							m_fifoPolicy;
		TaskBufferAtomic						m_atomicBuffer;

		std::unordered_map<TaskID, TaskState>	m_taskState;
	};
}
