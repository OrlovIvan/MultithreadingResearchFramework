#include "tp/ThreadPool.h"
#include "tp/Profiler.h"

namespace tpool
{
	ThreadPool::ThreadPool(ThreadPoolSettings settings) : m_settings(settings)
	{	
		createQueue(m_taskQueue, settings.queueType);

		for (size_t i = 0;i < settings.threadCount; ++i)
		{
			m_threads.emplace_back(&ThreadPool::workThreadLoop, this, m_stopSource.get_token());
		}

		if (settings.startCondition == ThreadPoolCreationState::Running)
			startThreads();

		if (settings.profilerState == ProfilerState::Activated)
			m_poolProfiler = std::make_shared<Profiler>(Profiler());
	}

	ThreadPool::~ThreadPool()
	{
		shutdown();
	}

	TaskID ThreadPool::submit(Task& task)
	{
		TaskID taskId{ m_taskIdGenerator->instance()->getId() };
		task.setTaskId(taskId, {});
		if(m_poolProfiler)
			task.setProfilerPtr(m_poolProfiler, {});
		if((*m_taskQueue)->push(std::move(Task(task))))
			return taskId;
		return 0;
	}

	void ThreadPool::startThreads()
	{
		pushToLog("Main thread. Time ThreadPool start: ", std::chrono::system_clock::now());
		m_startThreads.store(true, std::memory_order_relaxed);
	}

	void ThreadPool::shutdown()
	{
		pushToLog("Main thread shutting down at: ", std::chrono::system_clock::now());
		if (!m_startThreads)
			startThreads();

		m_stopSource.request_stop();
		for (auto& thread : m_threads)
		{
			if (thread.joinable())
			{
				thread.join();
			}
		}
		m_threads.clear();
		if (m_poolProfiler == nullptr)
		{
			m_stream << "Profiler deactivated. No task timings data collected \n";
		}
		pushToLog("Main thread is shut down at: ", std::chrono::system_clock::now());
	}

	void ThreadPool::workThreadLoop(std::stop_token stopToken)
	{
		while (!m_startThreads.load())
		{
			std::this_thread::sleep_for(Microseconds(1000));
		}

		while (!stopToken.stop_requested())
		{
			if (auto task = (*m_taskQueue)->pop(); task.has_value())
			{
				Task& taskObj = task.value();
				if ((*m_taskQueue)->getTaskState(taskObj.getTaskId()) != TaskState::Cancelled)
				{
					(*m_taskQueue)->setTaskState(taskObj, TaskState::Running); // make this task a new state
					taskObj.run();
					(*m_taskQueue)->setTaskState(taskObj, taskObj.getState()); // set current task state to stateQueue
					pushToLog(taskObj);
				}
				else
				{
					(*m_taskQueue)->setTaskState(taskObj, TaskState::Cancelled); // if this task was cancelled, set task state to Cancelled
				}
			}
			std::this_thread::sleep_for(Microseconds(1000));
		}
	}

	const TaskQueueType ThreadPool::getQueueType() const
	{
		if (m_taskQueue != nullptr)
			return (*m_taskQueue)->getQueueType();
		return TaskQueueType::Error;
	}

	TaskState ThreadPool::getTaskState(TaskID id)
	{
		return (*m_taskQueue)->getTaskState(id);
	}

	bool ThreadPool::cancelTask(TaskID id)
	{
		return (*m_taskQueue)->erase(id);
	}

	void ThreadPool::pushToLog(const std::string& str)
	{
		std::lock_guard<std::mutex> lock(m_logMutex);
		m_stream << str << std::endl;
	}

	void ThreadPool::pushToLog(const std::string& str, TimeStamp time)
	{
		std::lock_guard<std::mutex> lock(m_logMutex);
		m_stream << str << " " << time << std::endl;
	}

	void ThreadPool::pushToLog(const Task& task)
	{
		std::lock_guard<std::mutex> lock(m_logMutex);
		if (m_poolProfiler == nullptr)
		{
			return;
		}
		else
		{
			m_stream << "Task: " << task.getTaskId();
			if (auto creTime = task.getCreationTime(); creTime.has_value())
				m_stream << ".\t Created: " << creTime.value();
			else
				m_stream << ".\t No CreationTime ";

			if (auto startTime = task.getStartTime(); startTime.has_value())
				m_stream << ".\t Started: " << startTime.value();
			else
				m_stream << ".\t No StartTime ";

			if (auto finishTime = task.getFinishTime(); finishTime.has_value())
				m_stream << ".\t Finished: " << finishTime.value();
			else
				m_stream << ".\t No FinishTime ";

			if (auto queuedTime = task.getQueuedDurationTimeUs(); queuedTime.has_value())
				m_stream << ".\t Queued for: " << queuedTime.value();
			else
				m_stream << ".\t No QueuedTime ";

			if (auto runTime = task.getRunDurationTimeUs(); runTime.has_value())
				m_stream << ".\t Ran for: " << runTime.value();
			else
				m_stream << ".\t No RunTime ";
		}

		m_stream << std::endl;
	}

}// namespace tpool
