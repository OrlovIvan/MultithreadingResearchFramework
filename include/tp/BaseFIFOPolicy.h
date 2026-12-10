#pragma once

#include <optional>
#include <atomic>
#include "Task.h"
#include "common/FIFOPolicy.h"

namespace tpool
{
	using TaskPtr = std::unique_ptr<Task>;

	struct TaskSlotAtomic
	{
		TaskPtr				m_taskPtr;
		std::atomic<size_t>	m_seqNum;

		TaskSlotAtomic() = default;
		TaskSlotAtomic(const TaskSlotAtomic&) = delete;
		TaskSlotAtomic& operator=(const TaskSlotAtomic&) = delete;

		TaskSlotAtomic(TaskSlotAtomic&& other) noexcept
			: m_taskPtr(std::move(other.m_taskPtr)),
			m_seqNum(other.m_seqNum.load(std::memory_order_relaxed))
		{
		}

		TaskSlotAtomic& operator=(TaskSlotAtomic&& other) noexcept
		{
			if (this != &other)
			{
				m_taskPtr = std::move(other.m_taskPtr);
				m_seqNum.store(other.m_seqNum.load(std::memory_order_relaxed), std::memory_order_relaxed);
			}

			return *this;
		}
	};

	struct TaskSlot
	{
		TaskPtr		m_taskPtr;
		size_t		m_seqNum{ 0 };
	};
	using TaskBuffer = std::vector<TaskSlot>;
	using TaskBufferAtomic = std::vector<TaskSlotAtomic>;

	class BaseFIFOPolicy
	{
	public:
		BaseFIFOPolicy() = default;
		virtual ~BaseFIFOPolicy()
		{
			m_bufferPtr = nullptr;
			m_bufferPtrAtomic = nullptr;
		};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool empty() const = 0;
		virtual bool erase(TaskID id) = 0;
		virtual std::optional<TaskState> getTaskState(TaskID id) = 0;

		void setTaskBufferPtr(TaskBuffer* bufferPtr)
		{
			m_bufferPtr = bufferPtr;
			m_capacity = m_bufferPtr->size();
		}
		void setAtomicTaskBufferPtr(TaskBufferAtomic* bufferPtr)
		{
			m_bufferPtrAtomic = bufferPtr;
			m_capacity = m_bufferPtrAtomic->size();
		}

#ifdef _DEBUG
		size_t getMaxSize() const { return m_maxSize; }
#endif

	protected:
		template<class T>
		void setTaskState(T& slot, TaskState state)
		{
			slot.m_taskPtr->setTaskState(state, {});
		}

		TaskBuffer*			m_bufferPtr{};
		TaskBufferAtomic*	m_bufferPtrAtomic{};
		size_t				m_capacity{};

#ifdef _DEBUG
		size_t				m_maxSize{0};
#endif
	};

	using FifoPolicyPtr = std::unique_ptr<BaseFIFOPolicy>;

}
