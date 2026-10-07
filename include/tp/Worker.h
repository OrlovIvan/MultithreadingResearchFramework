#pragma once
#include <mutex>
#include <functional>

namespace tpool
{
	class ThreadPool;

	class WorkerKey
	{
		friend class ThreadPool;
	private:
		WorkerKey() {};
	};

	using funcPtr = void (ThreadPool::*)(std::stop_token);

	class Worker
	{
	public:
		Worker(funcPtr funcPtr, ThreadPool* tpool, std::stop_token token);
		Worker(Worker&& other)
		{
			m_thread = std::move(other.m_thread);
		}

		~Worker()
		{
			if (m_thread.joinable())
				m_thread.join();
		}

		bool joinable() const {	return m_thread.joinable();	}
		void join() { m_thread.join(); }
		std::jthread& getThread(WorkerKey key) { return m_thread; }

	private:
		
		std::jthread m_thread;
	};
}