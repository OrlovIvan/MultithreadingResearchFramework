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
			std::lock_guard<std::mutex> lock(m_queueOperationMutex);
			return m_fifoPolicy->erase(id);
			//return saveTaskStateToMap(id, TaskState::Cancelled); // make this task a Cancelled state to not run it after pop()
		}

		/*TaskState getTaskState(TaskID id) override
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			auto iter = m_taskState.find(id);
			if (iter != m_taskState.end())
				return iter->second;
			return TaskState::None;
		}*/

		std::optional<TaskState> getTaskStateOp(TaskID id) override
		{
			std::lock_guard<std::mutex> lock(m_queueOperationMutex);
			return m_fifoPolicy->getTaskState(id);
		}

		/*void setTaskState(Task& task, TaskState state) override
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			task.setTaskState(state, {});
			m_taskState[task.getTaskId()] = state;
		}

		void setTaskStatePtr(Task* task, TaskState state) override
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			task->setTaskState(state, {});
			m_taskState[task->getTaskId()] = state;
		}*/

	private:
		LockBasedQueue() = delete;

		/*bool saveTaskStateToMap(TaskID taskId, TaskState state)
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			if (auto iter = m_taskState.find(taskId); iter != m_taskState.end())
			{
				iter->second = state;
				return true;
			}
			return false;
		}*/

		TaskBuffer								m_buffer;

		std::mutex								m_queueOperationMutex;
		std::mutex								m_taskStateMutex;
		std::unordered_map<TaskID, TaskState>	m_taskState;
	};
}
