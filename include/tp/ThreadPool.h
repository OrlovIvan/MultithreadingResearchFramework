#pragma once

#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include "Task.h"
#include "tp/QueueCreator.h"

namespace tpool
{
	enum class ThreadPoolCreationState
	{
		Suspended,
		Running
	};

	struct ThreadPoolSettings
	{
		size_t							threadCount{ std::thread::hardware_concurrency() };
		TaskQueueType					queueType{ TaskQueueType::SimplePriorityQueue };
		ThreadPoolCreationState			startCondition{ ThreadPoolCreationState::Running };
		ProfilerState					profilerState{ ProfilerState::Deactivated };
	};

	class ThreadPool
	{
		public:
			explicit ThreadPool(ThreadPoolSettings settings = ThreadPoolSettings());
			~ThreadPool();

			size_t getThreadsCount() const { return m_threads.size(); }
			const ThreadPoolSettings getSettings() const { return m_settings; }
			const TaskQueueType getQueueType() const;
			const size_t getQueueSize() const { return (*m_taskQueue)->getSize(); }

			TaskID submit(Task& task);
			void startThreads();
			void shutdown();

			TaskState getTaskState(TaskID id);
			bool cancelTask(TaskID id);
			std::string getLog() const { return m_stream.str(); }

		private:
			void workThreadLoop(std::stop_token stopToken);
			void pushToLog(const std::string& str);
			void pushToLog(const std::string& str, TimeStamp time);
			void pushToLog(const Task& task);

			std::vector<std::jthread>			m_threads;
			std::mutex							m_logMutex;
			ThreadPoolSettings					m_settings;
			BaseTaskQueuePtr					m_taskQueue;
			std::stop_source					m_stopSource;
			std::atomic_bool					m_startThreads{false};
			TaskIDGenerator*					m_taskIdGenerator{nullptr};

			std::ostringstream					m_stream;
			ProfilerPtr							m_poolProfiler;
	};
}
