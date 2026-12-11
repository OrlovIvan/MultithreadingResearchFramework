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

		std::jthread m_thread;
	};
}