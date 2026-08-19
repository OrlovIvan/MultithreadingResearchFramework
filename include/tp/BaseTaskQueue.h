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
		virtual bool erase(TaskID id)
		{
			return saveTaskStateToMap(id, TaskState::Cancelled); // make this task a Cancelled state to not run it after pop()
		}
		TaskQueueType getQueueType() const { return m_type; }
		virtual size_t getSize() const = 0;
		TaskState getTaskState(TaskID id)
		{
			auto iter = m_taskState.find(id);
			if (iter != m_taskState.end())
				return iter->second;
			return TaskState::None;
		}

		void setTaskState(Task& task, TaskState state)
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
				m_taskState[taskId] = state;
				return true;
			}
			return false;
		}

		std::mutex								m_queueOperationMutex;
		std::mutex								m_taskStateMutex;
		TaskQueueType							m_type{ TaskQueueType::Error };
		std::unordered_map<TaskID, TaskState>	m_taskState;
	};
}
