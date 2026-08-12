#pragma once

#include <iostream>
#include <sstream>
#include "tp/CommonTaskStructs.h"
#include "TaskIDGenerator.h"
#include "Profiler.h"

namespace tpool
{
	class TaskStateKey
	{
		friend class BaseTaskQueue;
		friend class Task;
	private:
		TaskStateKey() {};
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
				{
					m_function();
					setTaskState(TaskState::Finished, {});
				}
			}
			catch (std::exception& e)
			{
				setTaskState(TaskState::Failed, {});
				m_error = e.what();
			}
			catch (...)
			{
				setTaskState(TaskState::Failed, {});
				m_error = "Undefined error";
			}			
		}

		void setTaskId(TaskID id, TaskIDKey key) { m_taskId = id; }
		void setTaskState(TaskState state, TaskStateKey key);
		void setProfilerPtr(ProfilerPtr ptr, ProfilerKey key) { m_profiler = ptr; }

		std::optional<TimeStamp> getCreationTime() const;
		std::optional<TimeStamp> getStartTime() const;
		std::optional<TimeStamp> getFinishTime() const;
		std::optional<Microseconds> getRunDurationTimeUs() const;
		std::optional<Microseconds> getQueuedDurationTimeUs() const;

	private:
		Task() = default;		// make default constructor inaccessible to avoid creation of an empty Task

		std::function<void()>	m_function;
		TaskID					m_taskId{};
		uint8_t					m_priority{};
		TaskState				m_state{ TaskState::None };
		std::string				m_description;
		std::string				m_error;
		TaskTimeStamps			m_timeStamps;
		ProfilerPtr				m_profiler;
	};

	std::string getStateName(TaskState state);

} //namespace tpool