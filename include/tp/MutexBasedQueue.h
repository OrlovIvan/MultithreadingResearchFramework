#pragma once

#include "BaseTaskQueue.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class LockBasedQueue : public BaseTaskQueue
	{
	public:
		LockBasedQueue(common::FIFOPolicy policy, size_t capacity);
		~LockBasedQueue() override {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_fifoPolicy->size(); }
		bool empty() override { return m_fifoPolicy->empty(); }

		bool erase(TaskID id) override
		{
			std::lock_guard<std::mutex> lock(m_queueOperationMutex);
			return m_fifoPolicy->erase(id);
		}

		std::optional<TaskState> getTaskStateOp(TaskID id) override
		{
			std::lock_guard<std::mutex> lock(m_queueOperationMutex);
			return m_fifoPolicy->getTaskState(id);
		}

	private:
		LockBasedQueue() = delete;

		TaskBuffer								m_buffer;
		std::mutex								m_queueOperationMutex;
		//std::mutex								m_taskStateMutex;
	};
}
