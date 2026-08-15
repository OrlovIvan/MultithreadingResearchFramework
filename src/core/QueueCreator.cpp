#include "tp/QueueCreator.h"
#include "tp/SimplePriorityTaskQueue.h"
#include "tp/GrowingPriorityTaskQueue.h"

void tpool::createQueue(BaseTaskQueuePtr& ptr, TaskQueueType queueType)
{
	switch (queueType)
	{
	case TaskQueueType::SimplePriorityQueue:
		ptr = std::make_unique<SimplePriorityTaskQueue>();
		break;
	case TaskQueueType::GrowingPriorityQueue:
		ptr = std::make_unique<GrowingPriorityTaskQueue>();
		break;
	case TaskQueueType::SPSC:
		// TODO:
		break;
	case TaskQueueType::MPMC:
		// TODO:
		break;
	}
}
