#pragma once

#include <functional>
#include <atomic>
#include <iostream>

namespace tpool
{
	class ThreadPool;
	class BaseTaskQueue;
	using TaskID = uint32_t;

	class TaskIDKey
	{
		friend class ThreadPool;
	private:
		TaskIDKey() {};
	};

	class TaskStateKey
	{
		friend class BaseTaskQueue;
	private:
		TaskStateKey() {};
	};

	class TaskIDGenerator
	{
	public:
		TaskIDGenerator* instance()
		{
			if (!ptr)
			{
				ptr = new TaskIDGenerator();
			}
			return ptr;
		}

		TaskID getId()
		{
			return m_id.fetch_add(1, std::memory_order_relaxed);
		}

	private:
		static TaskIDGenerator* ptr;
		TaskIDGenerator()
		{
			m_id.store(1, std::memory_order_relaxed);
		}

		std::atomic<TaskID> m_id;
	};

	enum class TaskState
	{
		None,
		Created,
		Queued,
		Running,
		Waiting,
		Finished,
		Failed,
		Cancelled
	};

	class Task
	{
	public:
		Task(std::function<void()> function, uint8_t priority = 0, std::string description = "");

		Task(const Task&) = default;
		Task(Task&&) = default;
		Task& operator=(const Task&) = default;
		Task& operator=(Task&&) = default;

		const TaskState getState() const	{ return m_state; }
		const uint8_t	getPriority() const { return m_priority; }
		const TaskID	getTaskId() const	{ return m_taskId; }

		void operator()()
		{
			run();
		}
		
		bool operator<(const Task& other) const { return m_priority < other.m_priority; }

		void run()
		{
			try
			{
				if (m_function)
					m_function();
			}
			catch (...)
			{
				m_state = TaskState::Failed;
				return;
			}
			m_state = TaskState::Finished;
		}

		void setTaskId(TaskID id, TaskIDKey key) { m_taskId = id; }
		void setTaskState(TaskState state, TaskStateKey key) { m_state = state;	}

	private:
		Task() = default;		// make default constructor inaccessible to avoid creation of an empty Task

		std::function<void()>	m_function;
		TaskID					m_taskId{};
		uint8_t					m_priority{};
		TaskState				m_state{ TaskState::None };
		std::string				m_description;
	};

	std::string getStateName(TaskState state);

} //namespace tpool