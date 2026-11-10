#pragma once
#include "BaseTaskQueue.h"
#include "TimerPriorityQueue.h"

namespace tpool
{
	enum FIFOPolicy
	{
		baselineFIFO,				// baseline. Pure FIFO
		strictFIFO,				// execution order FIFO. All Tasks should be executed in exact order they are in a queue
		priorityFIFO,			// baseline FIFO with priority
		priorityAgingFIFO,		// FIFO where task priority "ages" - grows with the time to avoid task overwaiting
		eachWorkerFIFO,			// each worker has its own task queue with FIFO policy
		eachWorkerFIFOStealing,	// each worker has its own task queue with FIFO policy, but other workers can steal tasks if their queue is empty
		strictFairnessFIFO
	};

	struct QueueSettings
	{
		TaskQueueType						queueType{ TaskQueueType::SimplePriorityQueue };
		TaskQueueType2						queueType2{ TaskQueueType2::LockBased };
		FIFOPolicy							fifoPolicy{ FIFOPolicy::baselineFIFO };
		// TODO: move these settings to a separate struct for FIFO + Aging policy
		common::Milliseconds				priorityOneMaxQueueTimeMs{ common::Milliseconds(50)};
		TimerPriorityQueuedTimeLaw			queueTimeLaw{ TimerPriorityQueuedTimeLaw::Linear };
		PolynomeCoefficients				customPolynomeCoefs;
	};

	void createQueue(BaseTaskQueuePtr& ptr, QueueSettings queueSettings);
}