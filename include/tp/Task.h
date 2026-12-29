#pragma once

#include <iostream>
#include <sstream>
#include <future>
#include <any>
#include "tp/CommonTaskStructs.h"
#include "TaskIDGenerator.h"
#include "profiler/Profiler.h"

namespace tpool
{
	class TaskStateKey
	{
		friend class LockBasedQueue;
		friend class LockFreeBasedQueue;
		friend class BaseFIFOPolicy;
		friend class Task;
	private:
		TaskStateKey() {};
	};

	class TaskPriorityKey
	{
		friend class TimerPriorityQueue;
	private:
		TaskPriorityKey() {};
	};

	class Task
	{
	public:
		Task(uint8_t priority, std::function<void()> function);

		template <typename Func, typename... Args>
		Task(uint8_t priority, Func&& function, Args&&... args);

		Task(const Task&);
		Task(Task&&) = default;
		Task& operator=(const Task&) = default;
		Task& operator=(Task&&) = default;

		const TaskState		getState() const	{ return m_state; }
		const uint8_t		getPriority() const { return m_priority; }
		const TaskID		getTaskId() const	{ return m_taskId; }
		const std::string	getDescription() const { return m_description; }
		bool				isCopied() const	{ return m_copied; }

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
					setTaskState(TaskState::Running, {});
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
		void setProfilerPtr(profiler::Profiler* ptr, profiler::ProfilerKey key) { m_profiler = ptr; }
		void setPriority(uint8_t priority, TaskPriorityKey key) { m_priority = priority; }
		void setDescription(std::string description) { m_description = description; }

		template <typename T>
		void setResultFuture(std::shared_future<T> future);

		template <typename T>
		std::shared_future<T> getResultFuture();

	private:
		Task() = default;		// make default constructor inaccessible to avoid creation of an empty Task

		std::function<void()>		m_function;
		std::any					m_futureResult;
		TaskID						m_taskId{};
		uint8_t						m_priority{};
		TaskState					m_state{ TaskState::None };
		std::string					m_description;
		std::string					m_error;
		common::TimeStamp			m_createdTime;
		profiler::Profiler*			m_profiler{nullptr};
		bool						m_copied{false};
	};

	std::string getStateName(TaskState state);

	template<typename Func, typename... Args>
	inline Task::Task(uint8_t priority, Func&& function, Args&&... args) :
		m_priority(priority)
	{
		m_taskId = TaskIDGenerator::instance()->getId();
		m_createdTime = common::SystemClock::now();
		setTaskState(TaskState::Created, {});
		m_function = [f = std::forward<Func>(function), ...args = std::forward<Args>(args)]() mutable
			{
				std::invoke(f, args...);
			};
	}

	template<typename T>
	inline void Task::setResultFuture(std::shared_future<T> future)
	{
		m_futureResult = std::move(future);
	}

	template<typename T>
	inline std::shared_future<T> Task::getResultFuture()
	{
		return std::any_cast<std::shared_future<T>>(m_futureResult);
	}

	// inputs: priority, function and its arguments
	// output: pair of a task object and a shared future for getting task result
	template<typename Func, typename... Args>
	auto makeTaskWithResult(uint8_t priority, Func&& function, Args&&... args)
	{
		using InvokedRes = std::invoke_result_t<Func, Args...>;
		
		auto promise_ptr = std::make_shared<std::promise<InvokedRes>>();
		std::shared_future<InvokedRes> future = promise_ptr->get_future().share();

		auto wrapper_callable = [f = std::forward<Func>(function),
			...args = std::forward<Args>(args),
			promise_ptr]() mutable
			{
				try
				{
					if constexpr (std::is_void_v<InvokedRes>)
					{
						std::invoke(f, args...);
						promise_ptr->set_value();
					}
					else
					{
						InvokedRes result = std::invoke(f, args...);
						promise_ptr->set_value(result);
					}
				}
				catch (...)
				{
					promise_ptr->set_exception(std::current_exception());
				}
			};

		Task task(priority, std::move(wrapper_callable));
		task.setResultFuture(future);

		return std::make_pair(std::move(task), std::move(future));
	}

} //namespace tpool
