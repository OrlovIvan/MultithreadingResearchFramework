#pragma once

#include "BaseTaskQueue.h"
#include "TimerPriorityQueue.h"

namespace tpool
{
	using BaseTaskQueuePtr = std::unique_ptr<BaseTaskQueue>;

	struct QueueSettings
	{
		TaskQueueType						queueType{ TaskQueueType::SimplePriorityQueue };
		common::Milliseconds				priorityOneMaxQueueTimeMs{ common::Milliseconds(50)};
		TimerPriorityQueuedTimeLaw			queueTimeLaw{ TimerPriorityQueuedTimeLaw::Linear };
		PolynomeCoefficients				customPolynomeCoefs;
	};

	void createQueue(BaseTaskQueuePtr& ptr, QueueSettings queueSettings);
}