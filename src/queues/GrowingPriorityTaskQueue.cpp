#include "../include/tp/GrowingPriorityTaskQueue.h"

using namespace tpool;

GrowingPriorityTaskQueue::~GrowingPriorityTaskQueue()
{
}

bool tpool::GrowingPriorityTaskQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_mutex);
	m_taskQueue.push(std::move(task));
	return true;
}

std::optional<Task> tpool::GrowingPriorityTaskQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_mutex);

	if (auto task = m_taskQueue.pop(); task.has_value())
	{
		return task.value();
	}
	
	return std::nullopt;
}

bool tpool::GrowingPriorityTaskQueue::empty()
{
	std::lock_guard<std::mutex> lock(m_mutex);
	return m_taskQueue.empty();
}
