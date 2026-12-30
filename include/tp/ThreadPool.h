#pragma once

#include <vector>
#include <thread>
#include <mutex>
#include <chrono>
#include <expected>
#include "Task.h"
//#include "tp/QueueCreator.h"
#include "logger/Logger.h"
#include "Settings.h"
#include "tp/Worker.h"
#include "tp/TaskScheduler.h"

namespace tpool
{
	using WorkerPtr = std::unique_ptr<Worker>;

	enum ThreadPoolCreationState
	{
		Suspended = 0,
		Running
	};

	enum ThreadsAffinity
	{
		NoAffinity = 0,
		Affinity
	};

	enum ShutdownWaitPolicy
	{
		ImmediateStop = 0,
		WaitForEmptyQueue,
		WaitTimeout
	};

	/*
	* Activated Profiler may increase work time up to 6 times more.
	* Use it only for debug purpose
	*/
	struct ThreadPoolSettings
	{
		unsigned int					threadCount{ std::thread::hardware_concurrency() };
		QueueSettings					queueSettings;
		ThreadPoolCreationState			startCondition{ ThreadPoolCreationState::Running };
		profiler::ProfilerState			profilerState{ profiler::ProfilerState::Deactivated };
		ThreadsAffinity					affinity{ ThreadsAffinity::NoAffinity };
		TaskPushSchedulingPolicy		taskSchedulingPolicy{ TaskPushSchedulingPolicy::commonFIFO};
	};

	class ThreadPool
	{
		public:
			explicit ThreadPool(ThreadPoolSettings settings = ThreadPoolSettings());
			~ThreadPool();

			size_t getThreadsCount() const { return m_workers.size(); }
			const ThreadPoolSettings getSettings() const { return m_settings; }
			const TaskQueueType getQueueType() const;
			const common::FIFOPolicy getFIFOPolicy() const { return m_taskScheduler.getFIFOPolicy(); }
			const size_t getQueueSize() const { return m_taskScheduler.getTaskQueueSize(); }
#ifdef _DEBUG
			size_t getMaxQueueSize() const { return m_taskQueue->getMaxSize(); }
#endif
			
			TaskID submit(Task& task);
			void startThreads();
			void shutdown(ShutdownWaitPolicy waitPolicy = ShutdownWaitPolicy::WaitForEmptyQueue, common::Milliseconds timeoutMs = common::Milliseconds(0));

			std::optional<TaskState> getTaskState(TaskID id);
			bool cancelTask(TaskID id);
			bool isAffnitySet() { return m_isAffinitySet; }

			std::optional<common::TimeStamp> getCreationTime(TaskID id);
			std::optional<common::TimeStamp> getStartTime(TaskID id);
			std::optional<common::TimeStamp> getFinishTime(TaskID id);
			std::expected<common::Microseconds, common::optMicroseconds> getRunDurationTimeUs(TaskID taskId);
			std::expected<common::Microseconds, common::optMicroseconds> getQueuedDurationTimeUs(tpool::TaskID taskId);
			std::optional<common::Microseconds> getRunMetric(profiler::ProfilingMetric metricType);
			std::optional<common::Microseconds> getQueuedMetric(profiler::ProfilingMetric metricType);

		private:
			bool setThreadsAffinity();
			void workThreadLoop(std::stop_token stopToken, unsigned int workerIndex);
			void pushToLog(const Task& task);

			std::vector<WorkerPtr>				m_workers;
			std::mutex							m_logMutex;
			ThreadPoolSettings					m_settings;

			TaskScheduler						m_taskScheduler;

			std::stop_source					m_stopSource;
			std::atomic_bool					m_startThreads{false};
			TaskIDGenerator*					m_taskIdGenerator{nullptr};

			std::ostringstream					m_stream;
			profiler::Profiler					m_poolProfiler;
			bool								m_isAffinitySet{};
			common::TimePoint					m_startTimePoint;
			common::TimePoint					m_shutdownTimePoint;
	};

	std::optional<ThreadPoolSettings> readSettingsFromFile(const std::string& filename);
	void fillThreadPoolSettings(ThreadPoolSettings& settings, const JsonParser::JsonValue& data);
}
