#include <algorithm>
#include <iostream>
#include "profiler/Profiler.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace profiler;
using namespace common;

void Profiler::processTaskTimeStamps(tpool::TaskID taskId, tpool::TaskState taskState)
{	
	if (!m_state) return;

	std::lock_guard<std::mutex> lock(m_profilerMutex);
	m_taskStateMap[taskId] = taskState;

	switch (taskState)
	{
		case TaskState::Created:
		{
			// Creation time saves saveTaskCreatedTime method
		}
		break;
		case TaskState::Queued:
		{
			m_timeStampsMap[taskId].queuedTimePoint = HighResClock::now();
		}
		break;
		case TaskState::Running:
		{
			m_timeStampsMap[taskId].startTime = SystemClock::now();
			m_timeStampsMap[taskId].startTimePoint = HighResClock::now();
			m_timeStampsMap[taskId].finishTime = m_timeStampsMap[taskId].startTime;
			m_timeStampsMap[taskId].finishTimePoint = m_timeStampsMap[taskId].startTimePoint;
		}
		break;
		case TaskState::Finished:
		case TaskState::Failed:
		{
			m_timeStampsMap[taskId].finishTime = SystemClock::now();
			m_timeStampsMap[taskId].finishTimePoint = HighResClock::now();
		}
		break;
	}
}

void Profiler::saveTaskCreatedTime(tpool::TaskID taskId, TimeStamp creationTime)
{
	m_timeStampsMap[taskId].createTime = creationTime;
}

std::optional<TimeStamp> Profiler::getCreationTime(tpool::TaskID taskId)
{
	std::lock_guard<std::mutex> lock(m_profilerMutex);
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return iter->second.createTime;
	return std::nullopt;	
}

std::optional<TimeStamp> Profiler::getStartTime(tpool::TaskID taskId)
{
	std::lock_guard<std::mutex> lock(m_profilerMutex);
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return iter->second.startTime;
	return std::nullopt;
}

std::optional<TimeStamp> Profiler::getFinishTime(tpool::TaskID taskId)
{
	std::lock_guard<std::mutex> lock(m_profilerMutex);
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return iter->second.finishTime;
	return std::nullopt;
}

// If task was already finished, return time amount from start to finish
// Otherwise, return std::unexpected: time from start until the method is called or nullopt if taskId wasn't found
std::expected<common::Microseconds, common::optMicroseconds> Profiler::getRunDurationTimeUs(tpool::TaskID taskId)
{
	std::lock_guard<std::mutex> lock(m_profilerMutex);
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
	{
		if (iter->second.finishTimePoint == TimePoint())	// task is not finished yet
			return std::unexpected(common::getDurationTime<Microseconds>(iter->second.startTimePoint, HighResClock::now()));

		return common::getDurationTime<Microseconds>(iter->second.startTimePoint, iter->second.finishTimePoint);
	}
	return std::unexpected(std::nullopt);
}

// If task was already started, return time amount it was kept in queue until start
// Otherwise, return std::unexpected: time from pushing the task to a queue until the method is called or nullopt if taskId wasn't found
std::expected<Microseconds, optMicroseconds> Profiler::getQueuedDurationTimeUs(tpool::TaskID taskId)
{
	std::lock_guard<std::mutex> lock(m_profilerMutex);
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
	{
		// in the case of the task was queued, but not started yet,
		// return time between pushing it to a queue and current moment
		if(iter->second.startTimePoint == TimePoint())		// task is not started yet
			return std::unexpected(common::getDurationTime<Microseconds>(iter->second.queuedTimePoint, HighResClock::now()));

		return common::getDurationTime<Microseconds>(iter->second.queuedTimePoint, iter->second.startTimePoint);
	}
	return std::unexpected(std::nullopt);
}

std::optional<Microseconds> Profiler::getRunMetric(ProfilingMetric metricType)
{
	if(m_state == ProfilerState::Deactivated || m_timeStampsMap.empty())
	{
		return std::nullopt;
	}

	std::lock_guard<std::mutex> lock(m_profilerMutex);
	
	return getMetric(getRunTimesSorted(), metricType);
}

std::vector<Microseconds> Profiler::getRunTimesSorted()
{
	if (m_timeStampsMap.size() == 0)
		return {};

	std::vector<Microseconds> runTimes(m_timeStampsMap.size());
	uint16_t index{ 0 };
	for (auto [_, taskTimes] : m_timeStampsMap)
	{
		runTimes[index++] = common::getDurationTime<Microseconds>(taskTimes.startTimePoint, taskTimes.finishTimePoint);
	}
	std::sort(runTimes.begin(), runTimes.end());
	return runTimes;
}

std::optional<Microseconds> Profiler::getQueuedMetric(ProfilingMetric metricType)
{
	if (m_state == ProfilerState::Deactivated || m_timeStampsMap.empty())
	{
		return std::nullopt;
	}

	std::lock_guard<std::mutex> lock(m_profilerMutex);

	return getMetric(getQueuedTimesSorted(), metricType);
}

std::vector<Microseconds> Profiler::getQueuedTimesSorted()
{
	if (m_timeStampsMap.size() == 0)
		return {};

	std::vector<Microseconds> runTimes(m_timeStampsMap.size());
	uint16_t index{ 0 };
	for (auto [_, taskTimes] : m_timeStampsMap)
	{
		runTimes[index++] = common::getDurationTime<Microseconds>(taskTimes.queuedTimePoint, taskTimes.startTimePoint);
	}
	std::sort(runTimes.begin(), runTimes.end());
	return runTimes;
}

std::optional<Microseconds> Profiler::getMetric(const std::vector<Microseconds>& tasksTimesSorted, ProfilingMetric metricType)
{
	if (tasksTimesSorted.size() == 0)
		return std::nullopt;

	uint16_t metricIndex{ 0 };
	switch (metricType)
	{
	case ProfilingMetric::p50:
		metricIndex = tasksTimesSorted.size() * 0.5;
		break;
	case ProfilingMetric::p75:
		metricIndex = tasksTimesSorted.size() * 0.75;
		break;
	case ProfilingMetric::p90:
		metricIndex = tasksTimesSorted.size() * 0.9;
		break;
	case ProfilingMetric::p95:
		metricIndex = tasksTimesSorted.size() * 0.95;
		break;
	case ProfilingMetric::p99:
		metricIndex = tasksTimesSorted.size() * 0.99;
		break;
	default:
		return std::nullopt;
	}

	return tasksTimesSorted[metricIndex];
}

std::optional<MetricsVector> Profiler::getAllQueuedMetrics()
{
	auto queuedTimesSorted = getQueuedTimesSorted();
	if (queuedTimesSorted.size() == 0)
		return std::nullopt;
	
	return getMetricVectorFilled(queuedTimesSorted);
}

std::optional<MetricsVector> Profiler::getAllRunMetrics()
{
	auto runTimesSorted = getRunTimesSorted();
	if (runTimesSorted.size() == 0)
		return std::nullopt;

	return getMetricVectorFilled(runTimesSorted);
}

// helper method to fill out vector of metrics
MetricsVector Profiler::getMetricVectorFilled(std::vector<Microseconds> timesSorted)
{
	MetricsVector result;
	for (uint8_t metric = pBegin; metric < pEnd; ++metric)
	{
		ProfilingMetric pMetric = static_cast<ProfilingMetric>(metric);
		result.push_back(MetricPair(pMetric, getMetric(timesSorted, pMetric).value()));
	}
	return result;
}

void Profiler::printAllQueuedMetrics(std::ostringstream& metricsStream)
{
	auto queuedMetrics = getAllQueuedMetrics();
	if (queuedMetrics.has_value())
	{
		metricsStream << std::endl << "Queued metrics:" << std::endl;
		for (auto metric : queuedMetrics.value())
		{
			metricsStream << getProfilingMetricName(metric.first) << " : " << metric.second << std::endl;
		}
	}
	else
	{
		return;
	}
	metricsStream << std::endl;
}

void Profiler::printAllRunMetrics(std::ostringstream& metricsStream)
{
	auto runMetrics = getAllRunMetrics();
	if (runMetrics.has_value())
	{
		metricsStream << "Run metrics:" << std::endl;
		for (auto metric : runMetrics.value())
		{
			metricsStream << getProfilingMetricName(metric.first) << " : " << metric.second << std::endl;
		}
	}
	else
	{
		return;
	}
	metricsStream << std::endl;
}

std::optional<tpool::TaskState> profiler::Profiler::getTaskState(tpool::TaskID taskId)
{
	std::lock_guard<std::mutex> lock(m_profilerMutex);
	auto stateIter = m_taskStateMap.find(taskId);
	if (stateIter != m_taskStateMap.end())
	{
		return std::optional<tpool::TaskState>(stateIter->second);
	}
	return std::nullopt;
}

namespace profiler
{
	std::string profiler::getProfilingMetricName(ProfilingMetric metricType)
	{
		switch (metricType)
		{
		case ProfilingMetric::p50:
			return "p50";
		case ProfilingMetric::p75:
			return "p75";
		case ProfilingMetric::p90:
			return "p90";
		case ProfilingMetric::p95:
			return "p95";
		case ProfilingMetric::p99:
			return "p99";
		}
		return "Unknown metric name";
	}

} // namespace profiler
