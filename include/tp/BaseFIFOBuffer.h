#pragma once

#include <optional>
#include "Task.h"
#include "common/FIFOPolicy.h"

namespace tpool
{
	using TaskPtr = std::unique_ptr<Task>;
	struct TaskSlot
	{
		TaskPtr m_taskPtr;
		size_t	m_seqNum{0};
	};
	using TaskBuffer = std::vector<TaskSlot>;

	class BaseFIFOBuffer
	{
	public:
		BaseFIFOBuffer() = default;
		~BaseFIFOBuffer() {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool empty() = 0;
		virtual bool erase(TaskID id) = 0;

	protected:

	};

	class BaseFIFOPolicy
	{
	public:
		BaseFIFOPolicy() = default;
		~BaseFIFOPolicy()
		{
			m_bufferPtr = nullptr;
		};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool empty() const = 0;
		void setTaskBufferPtr(TaskBuffer* bufferPtr)
		{
			m_bufferPtr = bufferPtr;
			m_capacity = m_bufferPtr->size();
		}

	protected:
		TaskBuffer* m_bufferPtr{};
		size_t		m_capacity{};
	};

}
