#pragma once

#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <expected>
#include "Task.h"
#include "tp/QueueCreator.h"
#include "tp/Logger.h"

namespace tpool
{
	enum class ThreadPoolCreationState
	{
		Suspended,
		Running
	};

	enum class ThreadsAffinity
	{
		NoAffinity,
		Affinity
	};

	enum class ShutdownWaitPolicy
	{
		ImmediateStop,
		WaitForEmptyQueue,
		WaitTimeout
	};

	struct ThreadPoolSettings
	{
		size_t							threadCount{ std::thread::hardware_concurrency() };
		QueueSettings					queueSettings;
		ThreadPoolCreationState			startCondition{ ThreadPoolCreationState::Running };
		profiler::ProfilerState			profilerState{ profiler::ProfilerState::Deactivated };
		ThreadsAffinity					affinity{ ThreadsAffinity::NoAffinity };
	};

	class ThreadPool
	{
		public:
			explicit ThreadPool(ThreadPoolSettings settings = ThreadPoolSettings());
			~ThreadPool();

			size_t getThreadsCount() const { return m_threads.size(); }
			const ThreadPoolSettings getSettings() const { return m_settings; }
			const TaskQueueType getQueueType() const;
			const size_t getQueueSize() const { return m_taskQueue->size(); }

			TaskID submit(Task& task);
			void startThreads();
			void shutdown(ShutdownWaitPolicy waitPolicy = ShutdownWaitPolicy::WaitForEmptyQueue, common::Milliseconds timeoutMs = common::Milliseconds(0));

			TaskState getTaskState(TaskID id);
			bool cancelTask(TaskID id);
			std::string getLog();

			std::optional<common::TimeStamp> getCreationTime(TaskID id);
			std::optional<common::TimeStamp> getStartTime(TaskID id);
			std::optional<common::TimeStamp> getFinishTime(TaskID id);
			std::expected<common::Microseconds, common::optMicroseconds> getRunDurationTimeUs(TaskID taskId);
			std::expected<common::Microseconds, common::optMicroseconds> getQueuedDurationTimeUs(tpool::TaskID taskId);
			std::optional<common::Microseconds> getRunMetric(profiler::ProfilingMetric metricType);
			std::optional<common::Microseconds> getQueuedMetric(profiler::ProfilingMetric metricType);

		private:
			bool setThreadsAffinity();
			void workThreadLoop(std::stop_token stopToken);
			void pushToLog(const std::string& str, profiler::LogType type = profiler::LogType::InfoLog);
			void pushToLog(const std::string& str, common::TimeStamp time, profiler::LogType type = profiler::LogType::InfoLog);
			void pushToLog(const Task& task, profiler::LogType type = profiler::LogType::InfoLog);

			std::vector<std::jthread>			m_threads;
			std::mutex							m_logMutex;
			ThreadPoolSettings					m_settings;
			BaseTaskQueuePtr					m_taskQueue;
			std::stop_source					m_stopSource;
			std::atomic_bool					m_startThreads{false};
			TaskIDGenerator*					m_taskIdGenerator{nullptr};

			std::ostringstream					m_stream;
			profiler::Profiler					m_poolProfiler;
	};
}
