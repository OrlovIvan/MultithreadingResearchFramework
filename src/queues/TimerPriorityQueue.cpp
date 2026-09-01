#include "../include/tp/TimerPriorityQueue.h"

using namespace tpool;
using namespace common;

TimerPriorityQueue::TimerPriorityQueue(Milliseconds priorityOneMaxQueueTimeMs, TimerPriorityQueuedTimeLaw queueTimeLaw, PolynomeCoefficients coefs)
	: m_priorityOneQueueTime(priorityOneMaxQueueTimeMs), m_queuedTimeLaw(queueTimeLaw), m_polynomialCoefficients(coefs)
{
}

bool TimerPriorityQueue::push(Task&& task)
{
	auto taskPriority = task.getPriority();

	// if there is no queue for this priority, we need to add all missing queues before this priority and for it
	if (taskPriority + 1 > m_priorityQueues.size())
	{
		for (auto i = m_priorityQueues.size(); i <= taskPriority;++i)
		{
			m_priorityQueues.push_back(TaskQueue());
		}
	}
	
	try
	{
		m_taskQueuedTimes[task.getTaskId()] = HighResClock::now();	// keeping time point when a task was queued
		m_priorityQueues.at(taskPriority).push(std::move(task));
	}
	catch (std::exception& e)
	{
		std::cerr << "TimerPriorityQueue::push error: " << e.what() << std::endl;
		return false;
	}
	return true;
}

std::optional<Task> TimerPriorityQueue::pop()
{
	if (!empty())
	{
		for (unsigned i = 0; i < m_priorityQueues.size();++i)
		{
			if (!m_priorityQueues[i].empty())
			{
				Task task{ m_priorityQueues[i].front() };
				m_priorityQueues[i].pop();

				reprioritizeTasks();

				m_taskQueuedTimes.erase(task.getTaskId());		// not necessary to keep task queued time anymore
				return task;
			}
		}
	}
	return std::nullopt;
}

bool TimerPriorityQueue::empty() const
{
	return size() == 0;
}

size_t TimerPriorityQueue::size() const
{
	size_t queuesSize{};
	for (unsigned i = 0; i < m_priorityQueues.size();++i)
	{
		//queuesSize += m_priorityQueues[i].size();
		queuesSize += size(i);
	}
	return queuesSize;
}

size_t TimerPriorityQueue::size(uint8_t priority) const
{
	if (priority > m_priorityQueues.size())
		return -1;
	return m_priorityQueues[priority].size();
}

void TimerPriorityQueue::reprioritizeTasks()
{
	for (unsigned priority = 1; priority < m_priorityQueues.size();++priority)
	{
		auto currentTimePoint = HighResClock::now();
		if (!m_priorityQueues[priority].empty())
		{
			size_t queueSize = m_priorityQueues[priority].size();
			for (int qIndex = 0;qIndex < queueSize;++qIndex)
			{
				Task task{ m_priorityQueues[priority].front() };
				m_priorityQueues[priority].pop();
				auto delay = common::getDurationTime<Milliseconds>(m_taskQueuedTimes[task.getTaskId()], currentTimePoint);
				if (delay > getMaxQueueTime(priority))
				{
					// if task is queued longer than maximum time, increase its priority and push to higher priority queue
					task.setPriority(priority - 1, {});
					m_priorityQueues[priority - 1].push(std::move(task));
				}
				else
				{
					// otherwise, push it back to queue for the current priority
					m_priorityQueues[priority].push(std::move(task));
				}
			}
		}
	}
}

// the method returns max time a task with certain priority may be queued
common::Milliseconds TimerPriorityQueue::getMaxQueueTime(uint8_t priority)
{
	switch (m_queuedTimeLaw)
	{
	case TimerPriorityQueuedTimeLaw::Linear:
		return m_priorityOneQueueTime * priority;
	case TimerPriorityQueuedTimeLaw::Quadratic:
		return m_priorityOneQueueTime * priority * priority;
	case TimerPriorityQueuedTimeLaw::Custom:
		return computePolynome(priority);
	}
	return common::Milliseconds(0);
}

common::Milliseconds TimerPriorityQueue::computePolynome(uint8_t priority)
{
	if (m_polynomialCoefficients.empty())
		return m_priorityOneQueueTime;

	auto size = m_polynomialCoefficients.size();
	common::Milliseconds result{};

	for (auto coefIndex = 0; coefIndex < size; ++coefIndex)
	{
		result += common::Milliseconds(static_cast<long long>(m_polynomialCoefficients[coefIndex] * pow(priority, size - 1 - coefIndex)));
	}

	return result;
}