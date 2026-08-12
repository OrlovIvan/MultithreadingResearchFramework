#pragma once

#include <unordered_map>
#include <chrono>
#include "tp/TaskIDGenerator.h"
#include "tp/CommonTaskStructs.h"

namespace tpool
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

	using TimeStampsMap = std::unordered_map<TaskID, TaskTimeStamps>;

	class ProfilerKey
	{
		friend class ThreadPool;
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
		Profiler() = default;

		void processTaskTimeStamps(TaskID taskId, TaskState taskState);

		std::optional<TimeStamp> getCreationTime(TaskID taskId) const;
		std::optional<TimeStamp> getStartTime(TaskID taskId) const;
		std::optional<TimeStamp> getFinishTime(TaskID taskId) const;
		std::optional<Microseconds> getRunDurationTimeUs(TaskID taskId) const;
		std::optional<Microseconds> getQueuedDurationTimeUs(TaskID taskId) const;

	private:
		TimeStampsMap		m_timeStampsMap;
	};

	using ProfilerPtr = std::shared_ptr<Profiler>;
}