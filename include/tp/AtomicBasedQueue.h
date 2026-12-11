#pragma once

#include "BaseTaskQueue.h"
#include <optional>
#include <mutex>

namespace tpool
{
	class LockFreeBasedQueue : public BaseTaskQueue
	{
	public:
		LockFreeBasedQueue(common::FIFOPolicy policy, size_t capacity);
		~LockFreeBasedQueue() override {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_fifoPolicy->size(); }
		bool empty() override { return m_fifoPolicy->empty(); }

		bool erase(TaskID id) override
		{
			return m_fifoPolicy->erase(id);
		}

		std::optional<TaskState> getTaskStateOp(TaskID id) override
		{
			return m_fifoPolicy->getTaskState(id);
		}

	private:
		LockFreeBasedQueue() = delete;

		TaskBufferAtomic						m_atomicBuffer;
	};
}
