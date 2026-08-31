#include "../include/tp/GrowingPriorityTaskQueue.h"

using namespace tpool;

GrowingPriorityTaskQueue::~GrowingPriorityTaskQueue()
{
}

bool GrowingPriorityTaskQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	MutexBasedQueue::setTaskState(task, TaskState::Queued); // make this task a new state

	return m_taskQueue.push(std::move(task));
}

std::optional<Task> GrowingPriorityTaskQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);

	if (auto opTask = m_taskQueue.pop(); opTask.has_value())
	{
		Task& task = opTask.value();
		auto taskStateFromQueue = getTaskState(task.getTaskId());
		if (task.getState() != taskStateFromQueue)
		{
			MutexBasedQueue::setTaskState(task, taskStateFromQueue);
		}

		return task;
	}
	
	return std::nullopt;
}

bool GrowingPriorityTaskQueue::erase(TaskID id)
{
	//TODO: erase task directly from the queue
	return MutexBasedQueue::erase(id); // make this task a Cancelled state to prevent running
}

bool GrowingPriorityTaskQueue::empty()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	return m_taskQueue.empty();
}
