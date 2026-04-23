#include "tp/Task.h"

using namespace tpool;

Task::Task(std::function<void()> function, uint8_t priority) : m_function(std::move(function)), m_priority(priority)
{
	m_state = TaskState::Created;
}
