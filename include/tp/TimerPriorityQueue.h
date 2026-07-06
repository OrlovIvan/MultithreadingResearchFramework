#pragma once
#include "Task.h"
#include <optional>
#include <queue>

namespace tpool
{
	class TimerPriorityQueue
	{
	public:
		TimerPriorityQueue() = default;
		~TimerPriorityQueue() {};

		void push(Task&& task);
		std::optional<Task> pop();
		bool empty() const;
		uint32_t size() const { return m_queue.size(); }

	private:

		std::queue<Task> m_queue;	//TODO: temporary decision to make it work
		//BinaryHeap m_queue;		// potential solution for priority growing
	};
} //namespace tpool
