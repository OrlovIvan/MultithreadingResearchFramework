#pragma once

#include <chrono>

namespace common
{
#define FIFOPolicyEnabled

	enum FIFOPolicy
	{
		noPolicy = 0,
		baselineFIFO,			// baseline. Pure FIFO
		strictFIFO,				// execution order FIFO. All Tasks should be executed in exact order they are in a queue
		priorityFIFO,			// baseline FIFO with priority which doesn't change
		priorityAgingFIFO,		// FIFO where task priority "ages" - grows with the time to avoid task overwaiting
		eachWorkerFIFO,			// each worker has its own task queue with FIFO policy
		eachWorkerFIFOStealing,	// each worker has its own task queue with FIFO policy, but other workers can steal tasks if their queue is empty
		strictFairnessFIFO
	};
}
