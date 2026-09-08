#pragma once

#include <unordered_map>
#include <chrono>
#include <mutex>
#include <expected>
#include "tp/TaskIDGenerator.h"
#include "tp/CommonTaskStructs.h"
#include "tp/Common.h"

namespace profiler
{
	struct TaskTimeStamps
	{
		common::TimeStamp	createTime;
		common::TimeStamp	startTime;
		common::TimeStamp	finishTime;

		common::TimePoint	queuedTimePoint;
		common::TimePoint	startTimePoint;
		common::TimePoint	finishTimePoint;
	};

	using TimeStampsMap = std::unordered_map<tpool::TaskID, TaskTimeStamps>;

	enum ProfilingMetric
	{
		p50,
		p75,
		p90,
		p95,
		p99
	};

	class ProfilerKey
	{
		friend class tpool::ThreadPool;
	private:
		ProfilerKey() {};
	};

	enum ProfilerState
	{
		Deactivated = 0,
		Activated
	};

	enum LogType
	{
		InfoLog = 0,
		ErrorLog,
		CriticalError
	};

	class Profiler
	{
	public:
		Profiler(ProfilerState state, ProfilerKey key) : m_state(state) {}

		void processTaskTimeStamps(tpool::TaskID taskId, tpool::TaskState taskState);
		void saveTaskCreatedTime(tpool::TaskID taskId, common::TimeStamp creationTime);

		std::optional<common::TimeStamp> getCreationTime(tpool::TaskID taskId);
		std::optional<common::TimeStamp> getStartTime(tpool::TaskID taskId);
		std::optional<common::TimeStamp> getFinishTime(tpool::TaskID taskId);

		std::expected<common::Microseconds, common::optMicroseconds> getRunDurationTimeUs(tpool::TaskID taskId);
		std::expected<common::Microseconds, common::optMicroseconds> getQueuedDurationTimeUs(tpool::TaskID taskId);

		std::optional<common::Microseconds> getRunMetric(ProfilingMetric metricType);
		std::optional<common::Microseconds> getQueuedMetric(ProfilingMetric metricType);

		ProfilerState getState() const { return m_state; }
		
	private:
		Profiler() = delete;
		Profiler(const Profiler&) = delete;
		
		std::optional<common::Microseconds> getMetric(std::vector<common::Microseconds>& runTimes, ProfilingMetric metricType);

		TimeStampsMap				m_timeStampsMap;
		std::mutex					m_profilerMutex;
		std::atomic<ProfilerState>	m_state;
	};

	std::string getProfilingMetricName(ProfilingMetric metricType);
	std::string getCPUAndMemoryInfo();
	std::string getLogTypeStr(LogType type);
}
