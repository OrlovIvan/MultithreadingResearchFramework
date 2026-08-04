#include "tp/ThreadPool.h"
#include "../include/tp/SimplePriorityTaskQueue.h"
#include "../include/tp/GrowingPriorityTaskQueue.h"

namespace tpool
{
	ThreadPool::ThreadPool(ThreadPoolSettings settings) : m_settings(settings)
	{		
		switch (settings.queueType)
		{
		case TaskQueueType::SimplePriorityQueue:
			m_taskQueue = std::make_unique<BaseTaskQueue*>(new SimplePriorityTaskQueue());
			break;
		case TaskQueueType::GrowingPriorityQueue:
			m_taskQueue = std::make_unique<BaseTaskQueue*>(new GrowingPriorityTaskQueue());
			break;
		case TaskQueueType::SPSC:
			// TODO:
			break;
		case TaskQueueType::MPMC:
			// TODO:
			break;
		}

		for (size_t i = 0;i < settings.threadCount; ++i)
		{
			m_threads.emplace_back(&ThreadPool::workThreadLoop, this, m_stopSource.get_token());
		}

		if (settings.startCondition == ThreadPoolCreationState::Running)
			startThreads();
	}

	ThreadPool::~ThreadPool()
	{
		shutdown();
	}

	TaskID ThreadPool::submit(Task& task)
	{
		TaskID taskId{ m_taskIdGenerator->instance()->getId() };
		task.setTaskId(taskId, {});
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
		m_stream << "Task: " << task.getTaskId();
		m_stream << ".\t Created: " << task.getCreationTime();
		m_stream << ".\t Started: " << task.getStartTime();
		m_stream << ".\t Finished: " << task.getFinishTime();
		m_stream << ".\t Queued for: " << task.getRunDurationTimeUs();
		m_stream << ".\t Ran for: " << task.getQueuedDurationTimeUs();

		m_stream << std::endl;
	}

}// namespace tpool
