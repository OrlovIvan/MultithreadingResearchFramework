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

	if (GlobalSettings::instance()->isMetricsActivated())
	{
		switch (m_state)
		{
		case TaskState::Created:
		{
			m_timeStamps.createTime = SystemClock::now();
		}
		break;
		case TaskState::Queued:
		{
			m_timeStamps.queuedTimePoint = HighResClock::now();
		}
		break;
		case TaskState::Running:
		{
			m_timeStamps.startTime = SystemClock::now();
			m_timeStamps.startTimePoint = HighResClock::now();
			m_timeStamps.finishTime = m_timeStamps.startTime;
			m_timeStamps.finishTimePoint = m_timeStamps.startTimePoint;
		}
		break;
		case TaskState::Finished:
		case TaskState::Failed:
		{
			m_timeStamps.finishTime = SystemClock::now();
			m_timeStamps.finishTimePoint = HighResClock::now();
		}
		break;
		}
	}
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
