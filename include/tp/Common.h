#pragma once

#include <chrono>

namespace common
{
	using TimeStamp = std::chrono::system_clock::time_point;
	using TimePoint = std::chrono::steady_clock::time_point;
	using SystemClock = std::chrono::system_clock;

	using Microseconds = std::chrono::microseconds;
	using Milliseconds = std::chrono::milliseconds;
	using HighResClock = std::chrono::high_resolution_clock;

	inline Microseconds getDurationTimeUs(TimePoint beginTime, TimePoint endTime)
	{
		return std::chrono::duration_cast<Microseconds>(endTime - beginTime);
	}
}
