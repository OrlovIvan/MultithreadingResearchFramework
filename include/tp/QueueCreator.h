#pragma once
#include "BaseTaskQueue.h"
#include "TimerPriorityQueue.h"
#include "common/FIFOPolicy.h"

namespace tpool
{
	struct QueueSettings
	{
		TaskQueueType						queueType{ TaskQueueType::SimplePriorityQueue };
		TaskQueueType2						queueType2{ TaskQueueType2::LockBased };
		size_t								capacity{ 1 << 10 };								// 1024 as default capacity
		common::FIFOPolicy					fifoPolicy{ common::FIFOPolicy::baselineFIFO };
		// TODO: move these settings to a separate struct for FIFO + Aging policy
		common::Milliseconds				priorityOneMaxQueueTimeMs{ common::Milliseconds(50)};
		TimerPriorityQueuedTimeLaw			queueTimeLaw{ TimerPriorityQueuedTimeLaw::Linear };
		PolynomeCoefficients				customPolynomeCoefs;
	};

	void createQueue(BaseTaskQueuePtr& ptr, QueueSettings queueSettings);
}