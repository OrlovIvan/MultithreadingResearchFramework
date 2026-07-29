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
		virtual bool erase(TaskID id) = 0;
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
			task.setTaskState(state, {});
			saveTaskStateToMap(task);
		}

		void saveTaskStateToMap(const Task& task)
		{
			m_taskState[task.getTaskId()] = task.getState();
		}

		void saveTaskStateToMap(TaskID taskId, TaskState state)
		{
			m_taskState[taskId] = state;
		}

	protected:
		std::mutex								m_mutex;
		TaskQueueType							m_type{ TaskQueueType::Error };
		std::unordered_map<TaskID, TaskState>	m_taskState;
	};
}
