#pragma once
#include "tp/Settings.h"
#include "tp/Task.h"
#include "tp/BaseTaskQueue.h"
#include "tp/QueueCreator.h"

namespace tpool
{
	enum TaskPushSchedulingPolicy
	{
		commonFIFO = 0,	// base FIFO loading for one queue
		equalLoad,		// each queue will get equal task number
		idleFirst		// empty queue will get new tasks first to balance queues length
	};

	class TaskScheduler
	{
	public:
		TaskScheduler(TaskPushSchedulingPolicy policy, const QueueSettings& queueSettings, unsigned int workerCount);

		bool submit(Task&& task, unsigned int workerIndex = 0);
		std::optional<Task> pop(unsigned int workerIndex = 0);
		bool taskQueueEmpty() const;
		const common::FIFOPolicy getFIFOPolicy() const;
		const size_t getTaskQueueSize() const;
		
		const TaskQueueType taskQueueType() const;
		std::optional<TaskState> getTaskState(TaskID id);
		bool erase(TaskID id);

	private:
		TaskScheduler() = delete;
		TaskScheduler(const TaskScheduler&) = delete;
		TaskScheduler(TaskScheduler&&) = delete;
		TaskScheduler& operator=(const TaskScheduler&) = delete;
		TaskScheduler& operator=(TaskScheduler&&) = delete;

		TaskPushSchedulingPolicy		m_pushSchedulingPolicy;
		BaseTaskQueuePtrVector			m_taskQueuesVector;
	};
}