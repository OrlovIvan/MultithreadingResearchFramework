#pragma once

#include <iostream>
#include <sstream>
#include <chrono>
#include "TaskIDGenerator.h"

namespace tpool
{
	using TimeStamp = std::chrono::system_clock::time_point;
	using TimePoint = std::chrono::steady_clock::time_point;
	using SystemClock = std::chrono::system_clock;

	using Microseconds = std::chrono::microseconds;
	using Milliseconds = std::chrono::milliseconds;
	using HighResClock = std::chrono::high_resolution_clock;

	class TaskStateKey
	{
		friend class BaseTaskQueue;
		friend class Task;
	private:
		TaskStateKey() {};
	};

	enum class TaskState
	{
		None,
		Created,
		Queued,
		Running,
		Waiting,	//TODO: time points
		Finished,
		Failed,
		Cancelled
	};

	struct TaskTimeStamps
	{
		TimeStamp	createTime;
		TimeStamp	startTime;
		TimeStamp	finishTime;

		TimePoint	queuedTimePoint;
		TimePoint	startTimePoint;
		TimePoint	finishTimePoint;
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

		TimeStamp getCreationTime() const {	return m_timeStamps.createTime;	}
		TimeStamp getStartTime() const { return m_timeStamps.startTime; }
		TimeStamp getFinishTime() const { return m_timeStamps.finishTime; }
		Microseconds getRunDurationTimeUs() const { return std::chrono::duration_cast<Microseconds>(m_timeStamps.finishTimePoint - m_timeStamps.startTimePoint); }
		Microseconds getQueuedDurationTimeUs() const { return std::chrono::duration_cast<Microseconds>(m_timeStamps.startTimePoint - m_timeStamps.queuedTimePoint); }

	private:
		Task() = default;		// make default constructor inaccessible to avoid creation of an empty Task

		std::function<void()>	m_function;
		TaskID					m_taskId{};
		uint8_t					m_priority{};
		TaskState				m_state{ TaskState::None };
		std::string				m_description;
		std::string				m_error;
		TaskTimeStamps			m_timeStamps;
	};

	std::string getStateName(TaskState state);

} //namespace tpool