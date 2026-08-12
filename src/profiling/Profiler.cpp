#include "tp/Profiler.h"
#include "tp/Settings.h"

using namespace tpool;

void Profiler::processTaskTimeStamps(TaskID taskId, TaskState taskState)
{
	switch (taskState)
	{
	case TaskState::Created:
	{
		m_timeStampsMap[taskId].createTime = SystemClock::now(); 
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

std::optional<TimeStamp> Profiler::getCreationTime(TaskID taskId) const
{
	auto iter = m_timeStampsMap.find(taskId);
	if(iter != m_timeStampsMap.end())
		return iter->second.createTime;
	return std::nullopt;
}

std::optional<TimeStamp> Profiler::getStartTime(TaskID taskId) const
{
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return iter->second.startTime;
	return std::nullopt;
}

std::optional<TimeStamp> Profiler::getFinishTime(TaskID taskId) const
{
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return iter->second.finishTime;
	return std::nullopt;
}

std::optional<Microseconds> Profiler::getRunDurationTimeUs(TaskID taskId) const
{
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return std::chrono::duration_cast<Microseconds>(iter->second.finishTimePoint - iter->second.startTimePoint);
	return std::nullopt;
}

std::optional<Microseconds> Profiler::getQueuedDurationTimeUs(TaskID taskId) const
{
	auto iter = m_timeStampsMap.find(taskId);
	if (iter != m_timeStampsMap.end())
		return std::chrono::duration_cast<Microseconds>(iter->second.startTimePoint - iter->second.queuedTimePoint);
	return std::nullopt;
}
