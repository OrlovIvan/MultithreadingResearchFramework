#include <algorithm>
#include <iostream>
#include <windows.h>
#include "tp/Profiler.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace profiler;
using namespace common;

void Profiler::processTaskTimeStamps(tpool::TaskID taskId, tpool::TaskState taskState)
{	
	if (m_state.load(std::memory_order_relaxed) == ProfilerState::Deactivated)
		return;

	std::lock_guard<std::mutex> lock(m_profilerMutex);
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
	if (m_state.load(std::memory_order_relaxed) == ProfilerState::Deactivated
		|| m_timeStampsMap.empty())
	{
		return std::nullopt;
	}

	std::lock_guard<std::mutex> lock(m_profilerMutex);
	std::vector<Microseconds> runTimes;
	runTimes.resize(m_timeStampsMap.size());
	uint16_t index{ 0 };
	for (auto [_, taskTimes] : m_timeStampsMap)
	{
		runTimes[index++] = common::getDurationTime<Microseconds>(taskTimes.startTimePoint, taskTimes.finishTimePoint);
	}
	
	return getMetric(runTimes, metricType);
}

std::optional<Microseconds> Profiler::getQueuedMetric(ProfilingMetric metricType)
{
	if (m_state.load(std::memory_order_relaxed) == ProfilerState::Deactivated
		|| m_timeStampsMap.empty())
	{
		return std::nullopt;
	}

	std::lock_guard<std::mutex> lock(m_profilerMutex);
	std::vector<Microseconds> runTimes;
	runTimes.resize(m_timeStampsMap.size());
	uint16_t index{ 0 };
	for (auto [_, taskTimes] : m_timeStampsMap)
	{
		runTimes[index++] = common::getDurationTime<Microseconds>(taskTimes.queuedTimePoint, taskTimes.startTimePoint);
	}

	return getMetric(runTimes, metricType);
}

std::optional<Microseconds> Profiler::getMetric(std::vector<Microseconds>& runTimes, ProfilingMetric metricType)
{
	std::sort(runTimes.begin(), runTimes.end());

	uint16_t metricIndex{ 0 };
	switch (metricType)
	{
	case ProfilingMetric::p50:
		metricIndex = runTimes.size() * 0.5;
		break;
	case ProfilingMetric::p75:
		metricIndex = runTimes.size() * 0.75;
		break;
	case ProfilingMetric::p90:
		metricIndex = runTimes.size() * 0.9;
		break;
	case ProfilingMetric::p95:
		metricIndex = runTimes.size() * 0.95;
		break;
	case ProfilingMetric::p99:
		metricIndex = runTimes.size() * 0.99;
		break;
	}

	return runTimes[metricIndex];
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

	std::string profiler::getCPUAndMemoryInfo()
	{
		try
		{
			int CPUInfo[4] = { -1 };
			unsigned   nExIds, i = 0;
			char CPUBrandString[0x40];
			// Get the information associated with each extended ID.
			__cpuid(CPUInfo, 0x80000000);
			nExIds = CPUInfo[0];
			for (i = 0x80000000; i <= nExIds; ++i)
			{
				__cpuid(CPUInfo, i);
				// Interpret CPU brand string
				if (i == 0x80000002)
					memcpy(CPUBrandString, CPUInfo, sizeof(CPUInfo));
				else if (i == 0x80000003)
					memcpy(CPUBrandString + 16, CPUInfo, sizeof(CPUInfo));
				else if (i == 0x80000004)
					memcpy(CPUBrandString + 32, CPUInfo, sizeof(CPUInfo));
			}
			//string includes manufacturer, model and clockspeed

			std::ostringstream os;
			os << "-----------------------" << std::endl;
			os << "CPU Type: " << CPUBrandString << std::endl;
			SYSTEM_INFO sysInfo;
			GetSystemInfo(&sysInfo);
			os << "Number of Cores: " << sysInfo.dwNumberOfProcessors << std::endl;

			MEMORYSTATUSEX statex;
			statex.dwLength = sizeof(statex);
			GlobalMemoryStatusEx(&statex);
			os << "Total System Memory: " << (statex.ullTotalPhys / 1024) / 1024 << "MB" << std::endl;
			os << "-----------------------" << std::endl;
			return os.str();
		}
		catch (...)
		{
			return "Reading CPU and Memory error";
		}
	}

	std::string profiler::getLogTypeStr(LogType type)
	{
		switch (type)
		{
		case LogType::CriticalError:
			return "CriticalError: ";
		case LogType::ErrorLog:
			return "Error: ";
		case LogType::InfoLog:
			return "Info: ";
		}
		return "UnknownLogEntry: ";
	}
} // namespace profiler
