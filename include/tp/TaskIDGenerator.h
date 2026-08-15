#pragma once

#include <functional>
#include <atomic>

namespace tpool
{
	using TaskID = uint32_t;

	class TaskIDKey
	{
		friend class ThreadPool;
	private:
		TaskIDKey() {};
	};

	class TaskIDGenerator
	{
	public:
		~TaskIDGenerator()
		{
			delete ptr;
			ptr = nullptr;
		}

		static TaskIDGenerator* instance()
		{
			if (!ptr)
			{
				ptr = new TaskIDGenerator();
			}
			return ptr;
		}

		TaskID getId()
		{
			return m_id.fetch_add(1, std::memory_order_relaxed);
		}

	private:
		static TaskIDGenerator* ptr;
		TaskIDGenerator()
		{
			m_id.store(1, std::memory_order_relaxed);
		}

		std::atomic<TaskID> m_id;
	};

} //namespace tpool