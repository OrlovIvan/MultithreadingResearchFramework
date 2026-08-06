#pragma once

#include <atomic>

namespace tpool
{
	class GlobalSettings
	{
	public:
		static GlobalSettings* instance(bool isMetricsActivated = false)
		{
			if (ptr == nullptr)
			{
				ptr = new GlobalSettings(isMetricsActivated);
			}
			return ptr;
		}

		bool isMetricsActivated() const
		{
			bool metrics = m_metricsActivated.load(std::memory_order_relaxed);
			return metrics;
		}
	private:
		GlobalSettings() = delete;
		GlobalSettings(bool isMetricksActivated = false)
		{
			m_metricsActivated.store(isMetricksActivated, std::memory_order_relaxed);
		}

		std::atomic_bool m_metricsActivated{};
		static GlobalSettings* ptr;
	};

} //namespace tpool
