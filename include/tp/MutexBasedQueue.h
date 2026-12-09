#pragma once

#include "BaseTaskQueue.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class LockBasedQueue : public BaseTaskQueue
	{
	public:
		LockBasedQueue(common::FIFOPolicy policy, size_t capacity);
		~LockBasedQueue() override {};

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
		LockBasedQueue() = delete;

		bool saveTaskStateToMap(TaskID taskId, TaskState state)
		{
			if (auto iter = m_taskState.find(taskId); iter != m_taskState.end())
			{
				iter->second = state;
				return true;
			}
			return false;
		}

		TaskBuffer								m_buffer;

		std::mutex								m_queueOperationMutex;
		std::unordered_map<TaskID, TaskState>	m_taskState;
	};
}
