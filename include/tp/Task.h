#pragma once

#include <functional>

namespace tpool
{
	enum class TaskState
	{
		None,
		Created,
		Queued,
		Running,
		Waiting,
		Finished,
		Cancelled
	};

	class Task
	{
	public:
		Task(std::function<void()> function, uint8_t priority = 0);

		Task(const Task&) = default;
		Task(Task&&) = default;
		Task& operator=(const Task&) = default;
		Task& operator=(Task&&) = default;

		const TaskState getState() const { return m_state; }
		const uint8_t	getPriority() const { return m_priority; }

		void operator()()
		{
			run();
		}
		
		bool operator<(const Task& other) const { return m_priority < other.m_priority; }

		void run()
		{
			m_state = TaskState::Running;
			if (m_function)
				m_function();
			m_state = TaskState::Finished;
		}

	private:
		Task() = default;		// make default constructor inaccessible to avoid creation of an empty Task

		std::function<void()>	m_function;
		uint8_t					m_priority;
		TaskState				m_state{ TaskState::None };
	};

} //namespace tpool