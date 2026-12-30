#include "tp/MutexBasedQueue.h"
#include "tp/QueueCreator.h"
#include "tp/BaselineFIFOPolicy.h"
#include "tp/PriorityFIFOPolicy.h"
#include "tp/StrictFIFOPolicy.h"
#include "tp/FIFOPerWorkerPolicy.h"

using namespace tpool;
using namespace common;

LockBasedQueue::LockBasedQueue(FIFOPolicy policy, size_t capacity) :
	BaseTaskQueue(policy, capacity),
	m_buffer(TaskBuffer(m_capacity))
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	m_type = TaskQueueType::LockBased;

	for (size_t i = 0; i < m_capacity; ++i)
	{
		m_buffer[i].m_seqNum = i;
	}

	switch (policy)
	{
	case baselineFIFO:
	{
		m_fifoPolicy = std::make_unique<BaselineFIFOPolicy>();
		m_fifoPolicy->setTaskBufferPtr(&m_buffer);
	}
	break;

	case strictFIFO:
	{
		//m_fifoQueue = std::make_unique<StrictFIFOBuffer>();
	}
	break;

	case priorityFIFO:
	{
		//m_fifoQueue = std::make_unique<PriorityFIFOBuffer>();
	}
	break;

	case priorityAgingFIFO:
	{
	}
	break;

	case eachWorkerFIFO:
	{
		m_fifoPolicy = std::make_unique<FIFOPerWorkerPolicy>();
		m_fifoPolicy->setTaskBufferPtr(&m_buffer);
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
	Task* taskPtr = &task;
	if (m_fifoPolicy->push(std::move(task)))
	{
		return true;
	}

	return false;
}

std::optional<Task> LockBasedQueue::pop()
{
	std::lock_guard<std::mutex> lock(m_queueOperationMutex);
	return m_fifoPolicy->pop();
}
