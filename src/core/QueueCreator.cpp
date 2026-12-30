#include "tp/QueueCreator.h"
#include "tp/MutexBasedQueue.h"
#include "tp/AtomicBasedQueue.h"
//#include "tp/SimplePriorityTaskQueue.h"
//#include "tp/GrowingPriorityTaskQueue.h"

using namespace common;

void tpool::createQueue(BaseTaskQueuePtrVector& queueVector, const QueueSettings& queueSettings, unsigned int workerCount)
{
	/*switch (queueSettings.queueType)
	{
	case TaskQueueType::SimplePriorityQueue:
		ptr = std::make_unique<SimplePriorityTaskQueue>();
		break;
	case TaskQueueType::GrowingPriorityQueue:
		ptr = std::make_unique<GrowingPriorityTaskQueue>(queueSettings.priorityOneMaxQueueTimeMs, queueSettings.queueTimeLaw, queueSettings.customPolynomeCoefs);
		break;
	case TaskQueueType::SPSC:
		// TODO:
		break;
	case TaskQueueType::MPMC:
		// TODO:
		break;
	}*/

	// if we have a policy that demands many queues (each one for each worker)
	auto queuesCount{ 1 };
	if (queueSettings.fifoPolicy >= FIFOPolicy::manyQueues)
	{
		queuesCount = workerCount;
	}

	queueVector.resize(queuesCount);

	for (auto i = 0; i < queuesCount; ++i)
	{
		BaseTaskQueuePtr ptr;
		switch (queueSettings.queueType)
		{
		case TaskQueueType::LockBased:
			ptr = std::make_shared<LockBasedQueue>(queueSettings.fifoPolicy, queueSettings.capacity);
			break;
		case TaskQueueType::LockFreeBased:
			ptr = std::make_shared<LockFreeBasedQueue>(queueSettings.fifoPolicy, queueSettings.capacity);
			break;
		}
		queueVector[i] = ptr;
	}
}
