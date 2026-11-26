#include "tp/MutexBasedQueue.h"
#include "tp/QueueCreator.h"
#include "tp/BaselineFIFOBuffer.h"
#include "tp/PriorityFIFOBuffer.h"
#include "tp/StrictFIFOBuffer.h"

using namespace tpool;
using namespace common;

LockBasedQueue::LockBasedQueue(FIFOPolicy policy) : BaseTaskQueue(policy)
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	m_type2 = TaskQueueType2::LockBased;
	switch (policy)
	{
	case baselineFIFO:
	{
		m_fifoQueue = std::make_unique<BaselineFIFOBuffer>();
	}
	break;

	case strictFIFO:
	{
		//m_fifoQueue = std::make_unique<StrictFIFOBuffer>();
	}
	break;

	case priorityFIFO:
	{
		m_fifoQueue = std::make_unique<PriorityFIFOBuffer>();
	}
	break;

	case priorityAgingFIFO:
	{
	}
	break;

	case eachWorkerFIFO:
	{
	}
	break;

	case eachWorkerFIFOStealing:
	{
	}
	break;

	case strictFairnessFIFO:
	{
	}
	break;

	default:
		throw(std::exception("Unknown FIFO policy"));
	}
}

bool LockBasedQueue::push(Task&& task)
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	if (m_fifoQueue->push(std::move(task)))
	{
		setTaskState(task, TaskState::Queued); // make this task a new state
		return true;
	}
	return false;
}

std::optional<Task> LockBasedQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);

	if (auto opTask = m_fifoQueue->pop(); opTask.has_value())
	{
		Task& task = opTask.value();
		auto taskStateFromQueue = getTaskState(task.getTaskId());
		if (task.getState() != taskStateFromQueue)
		{
			setTaskState(task, taskStateFromQueue);
		}

		return opTask;
	}

	return std::nullopt;
}
