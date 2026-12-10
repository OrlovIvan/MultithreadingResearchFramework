#pragma once

#include "BaseFIFOPolicy.h"
#include <optional>
#include <queue>

namespace tpool
{
	class BaselineFIFOPolicyAtomic : public BaseFIFOPolicy
	{
	public:
		BaselineFIFOPolicyAtomic() = default;
		~BaselineFIFOPolicyAtomic() override {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override{ return m_tail - m_head; }
		bool empty() const override { return m_tail == m_head; }
		bool erase(TaskID id) override;
		std::optional<TaskState> getTaskState(TaskID id) override;

	private:
		alignas(64) std::atomic<size_t>	m_head{ 0 };	// pop from head
		alignas(64)	size_t				m_tail{ 0 };	// push to tail
	};

}
