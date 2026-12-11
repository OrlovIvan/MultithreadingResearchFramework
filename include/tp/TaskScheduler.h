#pragma once
#include "tp/Settings.h"
#include "tp/Task.h"
#include "tp/BaseTaskQueue.h"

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
		TaskScheduler(TaskPushSchedulingPolicy policy)
			: m_pushSchedulingPolicy(policy)
		{}

		void setTaskQueue(BaseTaskQueuePtr taskQueuePtr) { m_taskQueue = taskQueuePtr; }
		bool submit(Task&& task);
		std::optional<Task> pop();

	private:
		TaskScheduler() = delete;
		TaskScheduler(const TaskScheduler&) = delete;
		TaskScheduler(TaskScheduler&&) = delete;
		TaskScheduler& operator=(const TaskScheduler&) = delete;
		TaskScheduler& operator=(TaskScheduler&&) = delete;

		TaskPushSchedulingPolicy	m_pushSchedulingPolicy;
		BaseTaskQueuePtr			m_taskQueue{nullptr};
	};
}