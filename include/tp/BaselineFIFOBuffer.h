#pragma once

#include "BaseFIFOBuffer.h"
#include <optional>
#include <queue>

namespace tpool
{
	class BaselineFIFOBuffer : public BaseFIFOBuffer
	{
	public:
		BaselineFIFOBuffer() = default;
		~BaselineFIFOBuffer() {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_taskQueue.size(); }
		bool empty() override { return m_taskQueue.empty(); }

		// intentionally not implemented as erase function is covered by LockBasedQueue::erase
		bool erase(TaskID id) override { return false; }

	protected:
		std::queue<Task> m_taskQueue;
	};

	class BaselineFIFOPolicy : public BaseFIFOPolicy
	{
	public:
		BaselineFIFOPolicy() = default;
		~BaselineFIFOPolicy() {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_tail - m_head; }
		bool empty() const override { return m_tail == m_head; }

	private:
		size_t	m_head{0};	// pop from head
		size_t	m_tail{0};	// push to tail
	};

}
