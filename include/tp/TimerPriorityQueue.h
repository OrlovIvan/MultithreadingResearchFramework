#pragma once
#include "Task.h"
#include "common/Common.h"
#include <optional>
#include <queue>

namespace tpool
{
	enum TimerPriorityQueuedTimeLaw
	{
		Linear,		// a*x, where a - constant time (priorityOneMaxQueueTimeMs, ms), x - priority level (>0)
		Quadratic,	// a*x^2, where a - constant time (priorityOneMaxQueueTimeMs, ms), x - priority level (>0)
		Custom		// polynomial function a*x^n + b*x^(n-1) + ... + const
	};

	using TaskQueue = std::queue<Task>;
	using PolynomeCoefficients = std::vector<double>;

	class TimerPriorityQueue
	{
	public:
		TimerPriorityQueue(common::Milliseconds priorityOneMaxQueueTimeMs,
			TimerPriorityQueuedTimeLaw queueTimeLaw = Linear,
			PolynomeCoefficients polynomeCoefs = PolynomeCoefficients());
		~TimerPriorityQueue() {};

		bool push(Task&& task);
		std::optional<Task> pop();
		bool empty() const;
		size_t size() const;
		size_t size(uint8_t priority) const;
		common::Milliseconds getPriorityOneQueueTimeMs() const { return m_priorityOneQueueTime;	}
		TimerPriorityQueuedTimeLaw getPriorityTimeLaw() const { return m_queuedTimeLaw; }

	private:
		void reprioritizeTasks();
		common::Milliseconds getMaxQueueTime(uint8_t priority);
		common::Milliseconds computePolynome(uint8_t priority);

		std::vector<TaskQueue>							m_priorityQueues;
		std::unordered_map<TaskID, common::TimePoint>	m_taskQueuedTimes;
		common::Milliseconds							m_priorityOneQueueTime;
		TimerPriorityQueuedTimeLaw						m_queuedTimeLaw{ TimerPriorityQueuedTimeLaw::Linear};
		PolynomeCoefficients							m_polynomialCoefficients; // polynome like ax^2 + bx + c where a,b,c are double coefficients (means milliseconds), x is priority
	};
} //namespace tpool
