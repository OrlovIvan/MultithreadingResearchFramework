#include "tp/Task.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace common;

Task::Task(std::function<void()> function, uint8_t priority, std::string description)
    : m_function(std::move(function)), m_priority(priority), m_description(description)
{
	m_taskId = TaskIDGenerator::instance()->getId();
	m_createdTime = SystemClock::now();
	setTaskState(TaskState::Created, {});
}

Task::Task(const Task& parentTask)
{
	m_function = parentTask.m_function;
	m_taskId = parentTask.m_taskId;
	m_priority = parentTask.m_priority;
	m_state = parentTask.m_state;
	m_description = parentTask.m_description;
	m_createdTime = SystemClock::now();
	m_profiler = parentTask.m_profiler;
	m_copied = true;						// now this instance of a task is a copy
}

inline void Task::setTaskState(TaskState state, TaskStateKey key)
{
	if (m_state != state)
	{
		m_state = state;

		if (m_profiler)
		{
			m_profiler->processTaskTimeStamps(m_taskId, m_state);

			// When task is pushed to a queue, save its creation time
			if (m_state == TaskState::Queued)
			{
				m_profiler->saveTaskCreatedTime(m_taskId, m_createdTime);
			}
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
