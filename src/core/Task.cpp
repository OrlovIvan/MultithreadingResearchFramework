#include "tp/Task.h"
#include "tp/Settings.h"

using namespace tpool;

Task::Task(std::function<void()> function, uint8_t priority, std::string description)
    : m_function(std::move(function)), m_priority(priority), m_description(description)
{
	setTaskState(TaskState::Created, {});
}

inline void Task::setTaskState(TaskState state, TaskStateKey key)
{
	m_state = state;

	if(m_profiler)
		m_profiler->processTaskTimeStamps(m_taskId, m_state);
}

std::optional<TimeStamp> Task::getCreationTime() const
{
	if (m_profiler)
		return m_profiler->getCreationTime(m_taskId);
	return std::nullopt;
}

std::optional<TimeStamp> Task::getStartTime() const
{
	if (m_profiler)
		return m_profiler->getStartTime(m_taskId);
	return std::nullopt;
}

std::optional<TimeStamp> Task::getFinishTime() const
{
	if (m_profiler)
		return m_profiler->getFinishTime(m_taskId);
	return std::nullopt;
}

std::optional<Microseconds> Task::getRunDurationTimeUs() const
{
	if (m_profiler)
		return m_profiler->getRunDurationTimeUs(m_taskId);
	return std::nullopt;
}

std::optional<Microseconds> Task::getQueuedDurationTimeUs() const
{
	if (m_profiler)
		return m_profiler->getQueuedDurationTimeUs(m_taskId);
	return std::nullopt;
}

std::string tpool::getStateName(TaskState state)
{
	switch (state)
	{
	case TaskState::Cancelled:
		return "Cancelled";
	case TaskState::Queued:
		return "Queued";
	case TaskState::Running:
		return "Running";
	case TaskState::Waiting:
		return "Waiting";
	case TaskState::Finished:
		return "Finished";
	case TaskState::Failed:
		return "Failed";
	case TaskState::Created:
		return "Created";
	}
	return "";
}
