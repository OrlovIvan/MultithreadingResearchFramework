#include "tp/ThreadPool.h"
#include "tp/Profiler.h"
#include "tp/Logger.h"
#include <windows.h>

using namespace tpool;
using namespace profiler;
using namespace common;
using namespace loggerNS;

namespace tpool
{
	const std::string threadNumError = "Number of working threads can't be 0";

	ThreadPool::ThreadPool(ThreadPoolSettings settings) : m_settings(settings), m_poolProfiler(settings.profilerState, {})
	{	
		if (!Logger::isLoggerInitialized())
		{
			std::string logName = "MRF log " + loggerNS::getTimeStamp() + ".log";
			Logger::instance(logName);
		}

		pushToLog(getCPUAndMemoryInfo());
		if (settings.threadCount == 0)
		{
			std::cout << "Error: " << threadNumError << std::endl;
			pushToLog(threadNumError, LogType::CriticalError);
		}

		createQueue(m_taskQueue, settings.queueSettings);

		for (size_t i = 0;i < settings.threadCount; ++i)
		{
			m_threads.emplace_back(&ThreadPool::workThreadLoop, this, m_stopSource.get_token());
		}
		setThreadsAffinity();

		if (settings.startCondition == ThreadPoolCreationState::Running)
			startThreads();
	}

	ThreadPool::~ThreadPool()
	{
		shutdown();
	}

	TaskID ThreadPool::submit(Task& task)
	{
		// copied task must not have the same ID
		if (task.isCopied())
		{
			task.setTaskId(m_taskIdGenerator->instance()->getId(), {});
		}

		if (m_poolProfiler.getState() == ProfilerState::Activated)
			task.setProfilerPtr(&m_poolProfiler, {});

		if (m_taskQueue->push(std::move(Task(task))))
			return task.getTaskId();

		return 0;
	}

	void ThreadPool::startThreads()
	{
		pushToLog("Main thread. Time ThreadPool start: ", std::chrono::system_clock::now());
		m_startThreads.store(true, std::memory_order_relaxed);

		if (m_threads.empty())
		{
			pushToLog("Unable to start ThreadPool: threads number is 0", LogType::CriticalError);
		}
	}

	void ThreadPool::shutdown(ShutdownWaitPolicy waitPolicy, Milliseconds timeoutMs)
	{
		pushToLog("Main thread shutting down at: ", std::chrono::system_clock::now());

		if (!m_startThreads)
			startThreads();

		switch (waitPolicy)
		{
		case ShutdownWaitPolicy::ImmediateStop:
			break;
		case ShutdownWaitPolicy::WaitForEmptyQueue:
		{
			pushToLog("WaitForEmptyQueue shutdown requested");
			if (m_threads.empty())
				break;

			while (!m_taskQueue->empty())
			{
				std::this_thread::sleep_for(Milliseconds(500));
			}
		}
			break;
		case ShutdownWaitPolicy::WaitTimeout:
		{
			if (m_threads.empty())
				break;

			std::ostringstream s;
			s << "WaitTimeout shutdown requested. Timeout: " << timeoutMs << std::endl;
			pushToLog(s.str());

			TimePoint waitStart = HighResClock::now();
			while (getDurationTime<Milliseconds>(waitStart, HighResClock::now()) < timeoutMs)
			{
				std::this_thread::sleep_for(Milliseconds(10));
			}
		}
			break;
		}

		m_stopSource.request_stop();
		for (auto& thread : m_threads)
		{
			if (thread.joinable())
			{
				thread.join();
			}
		}
		m_threads.clear();
		
		if(m_poolProfiler.getState() == ProfilerState::Deactivated)
		{
			m_stream << "Profiler deactivated. No task timings data collected \n";
		}
#ifdef _DEBUG
		std::ostringstream s;
		s << "Queue size(): " << m_taskQueue->size() << std::endl;
		pushToLog(s.str());
#endif

		pushToLog("Main thread is shut down at: ", std::chrono::system_clock::now());
	}

	bool ThreadPool::setThreadsAffinity()
	{
		//using namespace std::chrono_literals;
		if (m_settings.affinity == ThreadsAffinity::Affinity)
		{
			if (m_threads.size() <= std::thread::hardware_concurrency())
			{
				if (m_threads.empty())
					return false;

				for (unsigned int i = 0; i < m_threads.size(); ++i)
				{
					DWORD_PTR dw = SetThreadAffinityMask(m_threads[i].native_handle(), DWORD_PTR(1) << i);
					
					if (dw == 0)
					{
						DWORD dwErr = GetLastError();
						std::cerr << "SetThreadAffinityMask failed, GLE=" << dwErr << '\n';
						return false;
					}
				}
				pushToLog("CPU threads affinity set");
			}
			else
			{
				pushToLog("Cannot set CPU threads affinity. Number of threads is bigger than number of CPU cores", LogType::ErrorLog);
#ifdef _DEBUG
				std::cerr << "Error: Cannot set CPU threads affinity. Number of threads is bigger than number of CPU cores" << std::endl;
#endif
				return false;
			}
		}
		return true;
	}

	void ThreadPool::workThreadLoop(std::stop_token stopToken)
	{
		while (!m_startThreads.load())
		{
			std::this_thread::sleep_for(Microseconds(1000));
		}

		while (!stopToken.stop_requested())
		{
			if (auto task = m_taskQueue->pop(); task.has_value())
			{
				Task& taskObj = task.value();
				if(taskObj.getState() != TaskState::Cancelled)
				{
					m_taskQueue->setTaskState(taskObj, TaskState::Running); // make this task a new state
					taskObj.run();
					m_taskQueue->setTaskState(taskObj, taskObj.getState()); // set current task state to stateQueue
					pushToLog(taskObj);
				}
			}
			std::this_thread::sleep_for(Microseconds(1000));
		}
	}

	const TaskQueueType ThreadPool::getQueueType() const
	{
		if (m_taskQueue != nullptr)
			return m_taskQueue->getQueueType();
		return TaskQueueType::Error;
	}

	TaskState ThreadPool::getTaskState(TaskID id)
	{
		return m_taskQueue->getTaskState(id);
	}

	bool ThreadPool::cancelTask(TaskID id)
	{
		return m_taskQueue->erase(id);
	}

	void ThreadPool::pushToLog(const std::string& str, LogType type)
	{
		std::lock_guard<std::mutex> lock(m_logMutex);
		m_stream << getLogTypeStr(type);
		m_stream << str << std::endl;
	}

	void ThreadPool::pushToLog(const std::string& str, TimeStamp time, LogType type)
	{
		std::lock_guard<std::mutex> lock(m_logMutex);
		m_stream << getLogTypeStr(type);
		m_stream << str << " " << time << std::endl;
	}

	void ThreadPool::pushToLog(const Task& task, LogType type)
	{	
		if (m_poolProfiler.getState() == ProfilerState::Deactivated)
		{
			return;
		}
		else
		{
			std::lock_guard<std::mutex> lock(m_logMutex);
			m_stream << getLogTypeStr(type);

			TaskID id = task.getTaskId();
			m_stream << "Task: " << id;
			if (std::string desc = task.getDescription(); !desc.empty())
			{
				m_stream << " (" << desc << ")";
			}

			if (auto creTime = m_poolProfiler.getCreationTime(id); creTime.has_value())
				m_stream << ".\t Created: " << creTime.value();
			else
				m_stream << ".\t No CreationTime ";

			if (auto startTime = m_poolProfiler.getStartTime(id); startTime.has_value())
				m_stream << ".\t Started: " << startTime.value();
			else
				m_stream << ".\t No StartTime ";

			if (auto finishTime = m_poolProfiler.getFinishTime(id); finishTime.has_value())
				m_stream << ".\t Finished: " << finishTime.value();
			else
				m_stream << ".\t No FinishTime ";

			if (auto queuedTime = m_poolProfiler.getQueuedDurationTimeUs(id); queuedTime.has_value())
				m_stream << ".\t Queued for: " << queuedTime.value();
			else
				m_stream << ".\t No QueuedTime ";

			if (auto runTime = m_poolProfiler.getRunDurationTimeUs(id); runTime.has_value())
				m_stream << ".\t Ran for: " << runTime.value();
			else
				m_stream << ".\t No RunTime ";

			m_stream << std::endl;
		}
	}

	std::string ThreadPool::getLog()
	{
		std::lock_guard<std::mutex> lock(m_logMutex);
		return m_stream.str();
	}

	std::optional<TimeStamp> ThreadPool::getCreationTime(TaskID id)
	{
		if (m_poolProfiler.getState() == ProfilerState::Activated)
			return m_poolProfiler.getCreationTime(id);
		return std::nullopt;
	}

	std::optional<TimeStamp> ThreadPool::getStartTime(TaskID id)
	{
		if (m_poolProfiler.getState() == ProfilerState::Activated)
			return m_poolProfiler.getStartTime(id);
		return std::nullopt;
	}

	std::optional<TimeStamp> ThreadPool::getFinishTime(TaskID id)
	{
		if (m_poolProfiler.getState() == ProfilerState::Activated)
			return m_poolProfiler.getFinishTime(id);
		return std::nullopt;
	}

	// If task was already finished, return time amount from start to finish
	// Otherwise, return std::unexpected: time from start until the method is called or nullopt if taskId wasn't found
	std::expected<common::Microseconds, common::optMicroseconds> ThreadPool::getRunDurationTimeUs(TaskID taskId)
	{
		if (m_poolProfiler.getState() == ProfilerState::Activated)
			return m_poolProfiler.getRunDurationTimeUs(taskId);
		return std::unexpected(std::nullopt);
	}

	// If task was already started, return time amount it was kept in queue until start
	// Otherwise, return std::unexpected: time from pushing the task to a queue until the method is called or nullopt if taskId wasn't found
	std::expected<Microseconds, optMicroseconds> ThreadPool::getQueuedDurationTimeUs(TaskID taskId)
	{
		if (m_poolProfiler.getState() == ProfilerState::Activated) //TODO: maybe move check to Profiler
			return m_poolProfiler.getQueuedDurationTimeUs(taskId);
		return std::unexpected(std::nullopt);
	}

	std::optional<Microseconds> ThreadPool::getRunMetric(ProfilingMetric metricType)
	{
		return m_poolProfiler.getRunMetric(metricType);
	}

	std::optional<Microseconds> ThreadPool::getQueuedMetric(ProfilingMetric metricType)
	{
		return m_poolProfiler.getQueuedMetric(metricType);
	}

}// namespace tpool
