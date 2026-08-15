#pragma once

#include <unordered_map>
#include <chrono>
#include <mutex>
#include "tp/TaskIDGenerator.h"
#include "tp/CommonTaskStructs.h"

namespace profiler
{
	using TimeStamp = std::chrono::system_clock::time_point;
	using TimePoint = std::chrono::steady_clock::time_point;
	using SystemClock = std::chrono::system_clock;

	using Microseconds = std::chrono::microseconds;
	using Milliseconds = std::chrono::milliseconds;
	using HighResClock = std::chrono::high_resolution_clock;

	struct TaskTimeStamps
	{
		TimeStamp	createTime;
		TimeStamp	startTime;
		TimeStamp	finishTime;

		TimePoint	queuedTimePoint;
		TimePoint	startTimePoint;
		TimePoint	finishTimePoint;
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

	class Profiler
	{
	public:
		Profiler(ProfilerState state, ProfilerKey key) : m_state(state) {}

		void processTaskTimeStamps(tpool::TaskID taskId, tpool::TaskState taskState);
		void saveTaskCreatedTime(tpool::TaskID taskId, TimeStamp creationTime);

		std::optional<TimeStamp> getCreationTime(tpool::TaskID taskId);
		std::optional<TimeStamp> getStartTime(tpool::TaskID taskId);
		std::optional<TimeStamp> getFinishTime(tpool::TaskID taskId);
		std::optional<Microseconds> getRunDurationTimeUs(tpool::TaskID taskId);
		std::optional<Microseconds> getQueuedDurationTimeUs(tpool::TaskID taskId);

		std::optional<Microseconds> getRunMetric(ProfilingMetric metricType);
		std::optional<Microseconds> getQueuedMetric(ProfilingMetric metricType);

		ProfilerState getState() const { return m_state; }
		
	private:
		Profiler() = delete;
		Profiler(const Profiler&) = delete;
		Microseconds getDurationTimeUs(TimePoint start, TimePoint stop);
		std::optional<Microseconds> getMetric(std::vector<Microseconds>& runTimes, ProfilingMetric metricType);

		TimeStampsMap				m_timeStampsMap;
		std::mutex					m_profilerMutex;
		std::atomic<ProfilerState>	m_state;
	};

	std::string getProfilingMetricName(ProfilingMetric metricType);
	std::string getCPUAndMemoryInfo();
}
