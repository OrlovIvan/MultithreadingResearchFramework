#pragma once

#include "BaseFIFOPolicy.h"
#include <optional>
#include <queue>

namespace tpool
{
	/*class PriorityFIFOBuffer : public BaseFIFOBuffer
	{
	public:
		PriorityFIFOBuffer() = default;
		~PriorityFIFOBuffer() {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_taskQueue.size(); }
		bool empty() override { return m_taskQueue.empty(); }

		// intentionally not implemented as erase function is covered by LockBasedQueue::erase
		bool erase(TaskID id) override { return false; }

	protected:
		std::priority_queue<Task> m_taskQueue;
	};*/

}
