#include "tp/AtomicBasedQueue.h"
#include "tp/QueueCreator.h"
#include "tp/BaselineFIFOPolicyAtomic.h"
//#include "tp/PriorityFIFOPolicy.h"
//#include "tp/StrictFIFOPolicy.h"
#include "tp/FIFOPerWorkerPolicy.h"

using namespace tpool;
using namespace common;

LockFreeBasedQueue::LockFreeBasedQueue(FIFOPolicy policy, size_t capacity) :
	BaseTaskQueue(policy, capacity),
	m_atomicBuffer(TaskBufferAtomic(m_capacity))
{
	m_type = TaskQueueType::LockFreeBased;

	for (size_t i = 0; i < m_capacity; ++i)
	{
		m_atomicBuffer[i].m_seqNum.store(i, std::memory_order_relaxed);
	}

	switch (policy)
	{
	case baselineFIFO:
	{
		m_fifoPolicy = std::make_unique<BaselineFIFOPolicyAtomic>();
		m_fifoPolicy->setAtomicTaskBufferPtr(&m_atomicBuffer);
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
		//m_fifoPolicy = std::make_unique<FIFOPerWorkerPolicyAtomic>();
		//m_fifoPolicy->setTaskBufferPtr(&m_atomicBuffer);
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

bool LockFreeBasedQueue::push(Task&& task)
{
	Task* taskPtr = &task;
	if (m_fifoPolicy->push(std::move(task)))
	{
		return true;
	}

	return false;
}

std::optional<Task> LockFreeBasedQueue::pop()
{
	return m_fifoPolicy->pop();
}
