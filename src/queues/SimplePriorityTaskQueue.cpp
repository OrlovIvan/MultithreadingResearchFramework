#include "../include/tp/SimplePriorityTaskQueue.h"

using namespace tpool;

SimplePriorityTaskQueue::~SimplePriorityTaskQueue()
{
}

bool SimplePriorityTaskQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	BaseTaskQueue::setTaskState(task, TaskState::Queued); // make this task a new state

	m_taskQueue.push(std::move(task));
	return true;
}

std::optional<Task> SimplePriorityTaskQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	if (m_taskQueue.empty())
	{
		return std::nullopt;
	}

	Task task{ m_taskQueue.top() };
	m_taskQueue.pop();

	BaseTaskQueue::setTaskState(task, TaskState::Running); // make this task a new state
	
	return task;
}

bool SimplePriorityTaskQueue::erase(TaskID id)
{
	//TODO:
	return true;
}

bool SimplePriorityTaskQueue::empty()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_taskQueue.empty();
}
