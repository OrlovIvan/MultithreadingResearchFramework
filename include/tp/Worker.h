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

	using TheadLoopFunctionPtr = void (ThreadPool::*)(std::stop_token, unsigned int);

	class Worker
	{
	public:
		Worker(TheadLoopFunctionPtr funcPtr, ThreadPool* tpool, std::stop_token token, unsigned int index);
		Worker(Worker&& other) noexcept
		{
			m_thread = std::move(other.m_thread);
		}
		Worker& operator=(Worker&& other) noexcept
		{
			m_thread = std::move(other.m_thread);
		}

		~Worker();

		std::jthread& getThread(WorkerKey key) { return m_thread; }
		void shutdown();

	private:
		Worker(const Worker& other) = delete;
		Worker& operator=(const Worker& other) = delete;

		bool joinable() const { return m_thread.joinable(); }
		void join() { m_thread.join(); }

		unsigned int m_index;	// index (number) of this Worker instance. Assigning at the time of creation
		std::jthread m_thread;
	};
}