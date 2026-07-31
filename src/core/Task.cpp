#include "tp/Task.h"

using namespace tpool;

TaskIDGenerator* TaskIDGenerator::ptr = nullptr;

Task::Task(std::function<void()> function, uint8_t priority, std::string description)
    : m_function(std::move(function)), m_priority(priority), m_description(description)
{
	m_state = TaskState::Created;
	m_timeStamps.createTime = SystemClock::now();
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
}
