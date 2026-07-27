#include "../include/tp/SimplePriorityTaskQueue.h"

using namespace tpool;

SimplePriorityTaskQueue::~SimplePriorityTaskQueue()
{
}

bool tpool::SimplePriorityTaskQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_taskQueue.push(std::move(task));
	return true;
}

std::optional<Task> tpool::SimplePriorityTaskQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	if (m_taskQueue.empty())
	{
		return std::nullopt;
	}

	Task task = m_taskQueue.top();
	m_taskQueue.pop();
	
	return task;
}

bool tpool::SimplePriorityTaskQueue::empty()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_taskQueue.empty();
}
