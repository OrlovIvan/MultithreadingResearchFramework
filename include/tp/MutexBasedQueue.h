#pragma once

#include "BaseTaskQueue.h"
#include "BaseFIFOBuffer.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class MutexBasedQueue : public BaseTaskQueueOld
	{
	public:
		MutexBasedQueue() = default;
		~MutexBasedQueue() override {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool empty() = 0;
		bool erase(TaskID id) override
		{
			return saveTaskStateToMap(id, TaskState::Cancelled); // make this task a Cancelled state to not run it after pop()
		}

		TaskState getTaskState(TaskID id) override
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			auto iter = m_taskState.find(id);
			if (iter != m_taskState.end())
				return iter->second;
			return TaskState::None;
		}

		void setTaskState(Task& task, TaskState state) override
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			task.setTaskState(state, {});
			m_taskState[task.getTaskId()] = state;
		}

	protected:
		bool saveTaskStateToMap(TaskID taskId, TaskState state)
		{
			std::lock_guard<std::mutex> lock(m_taskStateMutex);
			if (auto iter = m_taskState.find(taskId); iter != m_taskState.end())
			{
				iter->second = state;
				return true;
			}
			return false;
		}

		std::mutex								m_queueOperationMutex;
		std::mutex								m_taskStateMutex;
		std::unordered_map<TaskID, TaskState>	m_taskState;
	};

	class LockBasedQueue : public BaseTaskQueue
	{
	public:
		LockBasedQueue(common::FIFOPolicy policy);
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
			//std::lock_guard<std::mutex> lock(m_taskStateMutex);
			auto iter = m_taskState.find(id);
			if (iter != m_taskState.end())
				return iter->second;
			return TaskState::None;
		}

		void setTaskState(Task& task, TaskState state) override
		{
			//std::lock_guard<std::mutex> lock(m_taskStateMutex);
			task.setTaskState(state, {});
			m_taskState[task.getTaskId()] = state;
		}

		void setTaskStatePtr(Task* task, TaskState state) override
		{
			//std::lock_guard<std::mutex> lock(m_taskStateMutex);
			task->setTaskState(state, {});
			m_taskState[task->getTaskId()] = state;
		}

	private:
		LockBasedQueue() = delete;

		bool saveTaskStateToMap(TaskID taskId, TaskState state)
		{
			//std::lock_guard<std::mutex> lock(m_taskStateMutex);
			if (auto iter = m_taskState.find(taskId); iter != m_taskState.end())
			{
				iter->second = state;
				return true;
			}
			return false;
		}

		size_t									m_capacity{ 1 << 7 }; // 32 // 1 << 13 = 8192
		FifoPolicyPtr							m_fifoPolicy;
		TaskBuffer								m_buffer;

		std::mutex								m_queueOperationMutex;
		//std::mutex								m_taskStateMutex;
		std::unordered_map<TaskID, TaskState>	m_taskState;
	};
}
