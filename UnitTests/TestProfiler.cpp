#include "pch.h"
#include "tp/Task.h"
#include "tp/Profiler.h"
#include "tp/ThreadPool.h"

using namespace tpool;
using namespace profiler;

TEST(TestProfiler, MemCPUInfo)
{
	auto info = getCPUName();
	EXPECT_FALSE(info.empty());
	std::cout << "-----------------------" << std::endl;
	std::cout << info << std::endl;
	std::cout << "-----------------------" << std::endl;
}

TEST(TestProfiler, TestMetrics)
{
	ThreadPool pool(ThreadPoolSettings{ .startCondition = ThreadPoolCreationState::Suspended, .profilerState = ProfilerState::Activated });
	std::vector<TaskID> tasksIds;

	const int taskCount = 100;
	for (int i = 0;i < taskCount;++i)
	{
		auto funcObj = [&]()
			{
				std::this_thread::sleep_for(Microseconds(50));
			};
		Task task(funcObj);
		pool.submit(task);
		tasksIds.push_back(task.getTaskId());
	}

	pool.startThreads();
	std::this_thread::sleep_for(Milliseconds(1000));
	pool.shutdown();

	std::vector<Microseconds> tasksRunTimes;
	for (int i = 0;i < taskCount;++i)
	{
		if(auto runTime = pool.getQueuedDurationTimeUs(tasksIds[i]); runTime.has_value())
		tasksRunTimes.push_back(runTime.value());
	}

	std::sort(tasksRunTimes.begin(), tasksRunTimes.end());
	EXPECT_EQ(tasksRunTimes[taskCount*0.5], pool.getQueuedMetric(ProfilingMetric::p50));
	EXPECT_EQ(tasksRunTimes[taskCount * 0.75], pool.getQueuedMetric(ProfilingMetric::p75));
	EXPECT_EQ(tasksRunTimes[taskCount * 0.90], pool.getQueuedMetric(ProfilingMetric::p90));
	EXPECT_EQ(tasksRunTimes[taskCount * 0.95], pool.getQueuedMetric(ProfilingMetric::p95));
	EXPECT_EQ(tasksRunTimes[taskCount * 0.99], pool.getQueuedMetric(ProfilingMetric::p99));
}
