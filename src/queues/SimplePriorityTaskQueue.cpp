#include "../include/tp/SimplePriorityTaskQueue.h"

using namespace tpool;

SimplePriorityTaskQueue::~SimplePriorityTaskQueue()
{
}

bool SimplePriorityTaskQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	MutexBasedQueue::setTaskState(task, TaskState::Queued); // make this task a new state

	m_taskQueue.push(std::move(task));
	return true;
}

std::optional<Task> SimplePriorityTaskQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	if (m_taskQueue.empty())
	{
		return std::nullopt;
	}

	Task task{ m_taskQueue.top() };
	m_taskQueue.pop();
	
	auto taskStateFromQueue = getTaskState(task.getTaskId());
	if (task.getState() != taskStateFromQueue)
	{
		MutexBasedQueue::setTaskState(task, taskStateFromQueue);
	}

	return task;
}

bool SimplePriorityTaskQueue::erase(TaskID id)
{
	// std::priority_queue doesn't support find() and popping from the middle
	// A task to be erased will be marked as cancelled and will not be executed
	return MutexBasedQueue::erase(id); // make this task a Cancelled state to prevent running
}

bool SimplePriorityTaskQueue::empty()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	return m_taskQueue.empty();
}
