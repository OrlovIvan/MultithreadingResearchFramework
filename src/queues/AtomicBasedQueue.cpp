#include "tp/AtomicBasedQueue.h"
#include "tp/QueueCreator.h"
#include "tp/BaselineFIFOPolicyAtomic.h"
//#include "tp/PriorityFIFOPolicy.h"
//#include "tp/StrictFIFOPolicy.h"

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
	int counter{20};	// there will be 20 attempts to push the new task into a buffer (approx 0,2 seconds)
	while (1)
	{
		Task* taskPtr = &task;
		if (m_fifoPolicy->push(std::move(task)))
		{
			//setTaskStatePtr(taskPtr, TaskState::Queued); // make this task a new state
			return true;
		}
		counter--;

		if (counter == 0)
			return false;
		std::this_thread::sleep_for(Milliseconds(10));
	}
}

std::optional<Task> LockFreeBasedQueue::pop()
{
	return m_fifoPolicy->pop();
	/*if (auto opTask = m_fifoPolicy->pop(); opTask.has_value())
	{
		Task& task = opTask.value();
		auto taskStateFromQueue = getTaskState(task.getTaskId());
		if (task.getState() != taskStateFromQueue)
		{
			setTaskStatePtr(&task, taskStateFromQueue);
		}

		return opTask;
	}

	return std::nullopt;*/
}
