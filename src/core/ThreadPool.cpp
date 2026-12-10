#include <windows.h>
#include "tp/ThreadPool.h"
#include "profiler/Profiler.h"
#include "logger/Logger.h"
#include "tp/Settings.h"
#include <filesystem>

using namespace tpool;
using namespace profiler;
using namespace common;
using namespace loggerNS;
using namespace JsonParser;

namespace tpool
{
	const std::string threadNumError = "Number of working threads can't be 0";

	ThreadPool::ThreadPool(ThreadPoolSettings settings)
		: m_settings(settings),
		m_poolProfiler(settings.profilerState, {}),
		m_taskScheduler(settings.taskSchedulingPolicy)
	{	
		if (!Logger::isLoggerInitialized())
		{
			std::string logName = "MRF log " + loggerNS::getTimeStamp() + ".log";
			Logger::instance(logName);
			DebugLog("Logger is initialized");
		}

		if (settings.threadCount == 0)
		{
			std::cout << "Error: " << threadNumError << std::endl;
			CriticalLog(threadNumError);
		}

		createQueue(m_taskQueue, settings.queueSettings);
		m_taskScheduler.setTaskQueue(m_taskQueue);

		for (size_t i = 0;i < settings.threadCount; ++i)
		{
			m_workers.emplace_back(std::move(new Worker(&ThreadPool::workThreadLoop, this, m_stopSource.get_token())));
		}

		m_isAffinitySet = setThreadsAffinity();

		if (settings.startCondition == ThreadPoolCreationState::Running)
			startThreads();
	}

	ThreadPool::~ThreadPool()
	{
		if(!m_workers.empty())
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
		InfoLog("Main thread. ThreadPool starts");
		m_startTimePoint = HighResClock::now();
		m_startThreads.store(true, std::memory_order_relaxed);

		if (m_workers.empty())
		{
			CriticalLog("Unable to start ThreadPool: Workers number is 0");
		}
	}

	void ThreadPool::shutdown(ShutdownWaitPolicy waitPolicy, Milliseconds timeoutMs)
	{
		InfoLog("Main thread is shutting down");

		if (!m_startThreads)
			startThreads();

		switch (waitPolicy)
		{
		case ShutdownWaitPolicy::ImmediateStop:
			break;
		case ShutdownWaitPolicy::WaitForEmptyQueue:
		{
			InfoLog("WaitForEmptyQueue shutdown requested");
			if (m_workers.empty())
				break;

			while (!m_taskQueue->empty())
			{
				std::this_thread::sleep_for(Milliseconds(500));
			}
		}
			break;
		case ShutdownWaitPolicy::WaitTimeout:
		{
			if (m_workers.empty())
				break;

			std::ostringstream s;
			s << "WaitTimeout shutdown requested. Timeout: " << timeoutMs << std::endl;
			InfoLog(s.str());

			TimePoint waitStart = HighResClock::now();
			while (getDurationTime<Milliseconds>(waitStart, HighResClock::now()) < timeoutMs)
			{
				std::this_thread::sleep_for(Milliseconds(10));
			}
		}
			break;
		}

		m_stopSource.request_stop();
		for (auto& worker : m_workers)
		{
			worker->shutdown();
		}
		m_workers.clear();
		
#ifdef _DEBUG
		std::ostringstream s;
		s << "Queue size(): " << m_taskQueue->size() << std::endl;
		DebugLog(s.str());
#endif
		m_shutdownTimePoint = HighResClock::now();
		InfoLog("Main thread is shut down");
		InfoLog("Working time: " + std::to_string(getDurationTime<Milliseconds>(m_startTimePoint, m_shutdownTimePoint).count()) + " ms");

		if (m_poolProfiler.getState() == ProfilerState::Activated)
		{
			std::ostringstream metricsStream;
			
			m_poolProfiler.printAllQueuedMetrics(metricsStream);
			m_poolProfiler.printAllRunMetrics(metricsStream);

			InfoLog(metricsStream.str());
		}
		else
		{
			DebugLog("Profiler deactivated. No task timings data collected");
		}
	}

	bool ThreadPool::setThreadsAffinity()
	{
		if (m_settings.affinity == ThreadsAffinity::Affinity)
		{
			if (m_workers.size() <= std::thread::hardware_concurrency())
			{
				if (m_workers.empty())
					return false;

				for (unsigned int i = 0; i < m_workers.size(); ++i)
				{
					DWORD_PTR dw = SetThreadAffinityMask(m_workers[i]->getThread({}).native_handle(), DWORD_PTR(1) << i);
					
					if (dw == 0)
					{
						DWORD dwErr = GetLastError();
						std::cerr << "SetThreadAffinityMask failed, GLE=" << dwErr << '\n';
						return false;
					}
				}
				InfoLog("CPU threads affinity set");
			}
			else
			{
				ErrorLog("Cannot set CPU threads affinity. Number of threads is bigger than number of CPU cores");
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
					//m_taskQueue->setTaskState(taskObj, TaskState::Running); // make this task a new state
					taskObj.run();
					//m_taskQueue->setTaskState(taskObj, taskObj.getState()); // set current task state to stateQueue
					pushToLog(taskObj);
				}
#ifdef _DEBUG
				else
				{
					std::cout << "Task with ID " << taskObj.getTaskId() << " was cancelled" << std::endl;
				}
#endif
			}
			std::this_thread::sleep_for(Microseconds(1000));
		}
	}

	const TaskQueueType ThreadPool::getQueueType() const
	{
		if (m_taskQueue != nullptr)
			return m_taskQueue->getQueueType();
		return TaskQueueType::NoType;
	}

	/*TaskState ThreadPool::getTaskState(TaskID id)
	{
		return m_taskQueue->getTaskState(id);
	}*/

	std::optional<TaskState> ThreadPool::getTaskStateOp(TaskID id)
	{
		return m_taskQueue->getTaskStateOp(id);
	}

	bool ThreadPool::cancelTask(TaskID id)
	{
		return m_taskQueue->erase(id);
	}

	void ThreadPool::pushToLog(const Task& task)
	{	
		if (m_poolProfiler.getState() == ProfilerState::Deactivated)
		{
			return;
		}
		else
		{
			std::lock_guard<std::mutex> lock(m_logMutex);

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
			DebugLog(m_stream.str());
			m_stream.clear();
		}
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

	void fillThreadPoolSettings(ThreadPoolSettings& settings, const JsonValue& data)
	{
		auto& jsonMap = (*data.json);
		settings.threadCount = jsonMap["ThreadCount"].int_value;

		auto& jsonQueueSettings = (*jsonMap["QueueSettings"].json);
		settings.queueSettings.queueType = (TaskQueueType)jsonQueueSettings["TaskQueueType"].int_value;
		settings.queueSettings.priorityOneMaxQueueTimeMs = (Milliseconds)jsonQueueSettings["MaxQueueTimeMs"].int_value;
		settings.queueSettings.queueTimeLaw = (TimerPriorityQueuedTimeLaw)jsonQueueSettings["QueueTimeLaw"].int_value;

		auto& jsonPolynomeSettings = (*jsonQueueSettings["PolynomeCoefficients"].json);
		for (uint8_t i = 1; i <= jsonPolynomeSettings.size(); ++i)
		{
			settings.queueSettings.customPolynomeCoefs.push_back(jsonPolynomeSettings[std::to_string(i)].double_value);
		}
		
		settings.startCondition = (ThreadPoolCreationState)jsonMap["ThreadPoolCreationState"].int_value;
		settings.profilerState = (ProfilerState)jsonMap["ProfilerState"].int_value;
		settings.affinity = (ThreadsAffinity)(jsonMap["ThreadsAffinity"].int_value);
	}

	std::optional<ThreadPoolSettings> readSettingsFromFile(const std::string& filename)
	{	
		if (filename.empty())
		{
			ErrorLog("Config file name is empty!");
			std::cout << "Config file name is empty!" << std::endl;
			return std::nullopt;
		}

		std::string textStr;
		JsonParser::ReadFile(filename, textStr);
		if (textStr.empty())
		{
			std::cout << "Reading file " << filename << " error!" << std::endl;
			return std::nullopt;
		}

		auto textIter = textStr.begin();
		JsonValue parsed = ParseJsonHelper(textStr, textIter);

		ThreadPoolSettings settings;
		fillThreadPoolSettings(settings, parsed);

		return settings;
	}

}// namespace tpool
