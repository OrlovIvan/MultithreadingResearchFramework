#pragma once

#include <functional>
#include <atomic>
#include <iostream>
#include <sstream>
#include <chrono>

namespace tpool
{
	class ThreadPool;
	class BaseTaskQueue;

	using TaskID = uint32_t;
	using TimeStamp = std::chrono::system_clock::time_point;
	using TimePoint = std::chrono::steady_clock::time_point;
	using SystemClock = std::chrono::system_clock;

	using Microseconds = std::chrono::microseconds;
	using Milliseconds = std::chrono::milliseconds;
	using HighResClock = std::chrono::high_resolution_clock;

	class TaskIDKey
	{
		friend class ThreadPool;
	private:
		TaskIDKey() {};
	};

	class TaskStateKey
	{
		friend class BaseTaskQueue;
		friend class Task;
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
		Waiting,	//TODO:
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
					m_function();
			}
			catch (...)
			{
				setTaskState(TaskState::Failed, {});
				return;
			}
			setTaskState(TaskState::Finished, {});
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
		TaskTimeStamps			m_timeStamps;
	};

	std::string getStateName(TaskState state);

} //namespace tpool