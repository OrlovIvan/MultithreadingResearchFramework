#include "tp/QueueCreator.h"
#include "tp/MutexBasedQueue.h"
#include "tp/AtomicBasedQueue.h"
//#include "tp/SimplePriorityTaskQueue.h"
//#include "tp/GrowingPriorityTaskQueue.h"

void tpool::createQueue(BaseTaskQueuePtr& ptr, const QueueSettings& queueSettings)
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
	switch (queueSettings.queueType)
	{
	case TaskQueueType::LockBased:
		ptr = std::make_shared<LockBasedQueue>(queueSettings.fifoPolicy, queueSettings.capacity);
		break;
	case TaskQueueType::LockFreeBased:
		ptr = std::make_shared<LockFreeBasedQueue>(queueSettings.fifoPolicy, queueSettings.capacity);
		break;
	}
}
