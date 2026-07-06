#include "../include/tp/TimerPriorityQueue.h"

using namespace tpool;

void tpool::TimerPriorityQueue::push(Task&& task)
{
	m_queue.push(task);
}

std::optional<Task> tpool::TimerPriorityQueue::pop()
{
	if (!empty())
	{
		Task task = m_queue.front();
		m_queue.pop();
	}
	return std::nullopt;
}

bool tpool::TimerPriorityQueue::empty() const
{
	return m_queue.empty();
}