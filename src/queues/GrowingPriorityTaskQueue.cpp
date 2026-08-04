#include "../include/tp/GrowingPriorityTaskQueue.h"

using namespace tpool;

GrowingPriorityTaskQueue::~GrowingPriorityTaskQueue()
{
}

bool GrowingPriorityTaskQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	BaseTaskQueue::setTaskState(task, TaskState::Queued); // make this task a new state

	m_taskQueue.push(std::move(task));	
	return true;
}

std::optional<Task> GrowingPriorityTaskQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);

	if (auto result = m_taskQueue.pop(); result.has_value())
	{
		return result.value();
	}
	
	return std::nullopt;
}

bool GrowingPriorityTaskQueue::erase(TaskID id)
{
	//TODO: erase task directly from the queue
	return true;
}

bool GrowingPriorityTaskQueue::empty()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	return m_taskQueue.empty();
}
