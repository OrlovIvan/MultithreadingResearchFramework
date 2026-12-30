#pragma once

#include "BaseFIFOPolicy.h"
#include <optional>
#include <queue>

namespace tpool
{
	class FIFOPerWorkerPolicy : public BaseFIFOPolicy
	{
	public:
		FIFOPerWorkerPolicy() = default;
		~FIFOPerWorkerPolicy() override {};

		bool push(Task&&) override;
		std::optional<Task> pop() override;
		size_t size() const override { return m_tail - m_head; }
		bool empty() const override { return m_tail == m_head; }
		bool erase(TaskID id) override;
		std::optional<TaskState> getTaskState(TaskID id) override;

	private:
		size_t	m_head{0};	// pop from head
		size_t	m_tail{0};	// push to tail
	};
}
