#pragma once

#include "BaseTaskQueue.h"

namespace tpool
{
	using BaseTaskQueuePtr = std::unique_ptr<BaseTaskQueue*>;

	void createQueue(BaseTaskQueuePtr& ptr, TaskQueueType queueType);
}