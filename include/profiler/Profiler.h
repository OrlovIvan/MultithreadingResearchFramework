#pragma once

#include <unordered_map>
#include <chrono>
#include <mutex>
#include <expected>
#include <optional>
#include "tp/TaskIDGenerator.h"
#include "tp/CommonTaskStructs.h"
#include "common/Common.h"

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

	enum ProfilingMetric
	{
		pBegin = 0,
		p50 = pBegin,
		p75,
		p90,
		p95,
		p99,
		pEnd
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

	using TimeStampsMap = std::unordered_map<tpool::TaskID, TaskTimeStamps>;
	using TaskStatusMap = std::unordered_map<tpool::TaskID, tpool::TaskState>;
	using MetricPair = std::pair<ProfilingMetric, common::Microseconds>;
	using MetricsVector = std::vector<MetricPair>;

	class Profiler
	{
	public:
		Profiler(ProfilerState state, ProfilerKey key) : m_state(state) {}

		void processTaskTimeStamps(tpool::TaskID taskId, tpool::TaskState taskState); // TODO: probably worth to defend by Key class
		void saveTaskCreatedTime(tpool::TaskID taskId, common::TimeStamp creationTime);

		std::optional<common::TimeStamp> getCreationTime(tpool::TaskID taskId);
		std::optional<common::TimeStamp> getStartTime(tpool::TaskID taskId);
		std::optional<common::TimeStamp> getFinishTime(tpool::TaskID taskId);

		std::expected<common::Microseconds, common::optMicroseconds> getRunDurationTimeUs(tpool::TaskID taskId);
		std::expected<common::Microseconds, common::optMicroseconds> getQueuedDurationTimeUs(tpool::TaskID taskId);

		std::optional<common::Microseconds> getRunMetric(ProfilingMetric metricType);
		std::optional<common::Microseconds> getQueuedMetric(ProfilingMetric metricType);
		std::optional<MetricsVector> getAllQueuedMetrics();
		std::optional<MetricsVector> getAllRunMetrics();
		void printAllQueuedMetrics(std::ostringstream& metricsStream);
		void printAllRunMetrics(std::ostringstream& metricsStream);

		ProfilerState getState() const { return m_state; }
		std::optional<tpool::TaskState> getTaskState(tpool::TaskID taskId);

	private:
		Profiler() = delete;
		Profiler(const Profiler&) = delete;
		
		std::vector<common::Microseconds> getQueuedTimesSorted();
		std::vector<common::Microseconds> getRunTimesSorted();
		std::optional<common::Microseconds> getMetric(const std::vector<common::Microseconds>& tasksTimesSorted, ProfilingMetric metricType);
		MetricsVector getMetricVectorFilled(std::vector<common::Microseconds> timesSorted);

		TimeStampsMap				m_timeStampsMap;
		TaskStatusMap				m_taskStateMap;
		std::mutex					m_profilerMutex;
		ProfilerState				m_state;
	};

	std::string getProfilingMetricName(ProfilingMetric metricType);
}
