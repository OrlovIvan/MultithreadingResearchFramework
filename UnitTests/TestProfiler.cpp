#include "pch.h"
#include "tp/Task.h"
#include "tp/Profiler.h"
#include "tp/ThreadPool.h"

using namespace tpool;
using namespace profiler;
using namespace common;

TEST(TestProfiler, MemCPUInfo)
{
	auto info = getCPUAndMemoryInfo();
	EXPECT_FALSE(info.empty());
	std::cout << info << std::endl;
}

TEST(TestProfiler, TestMetricsNames)
{
	EXPECT_EQ(profiler::getProfilingMetricName(ProfilingMetric::p50), "p50");
	EXPECT_EQ(profiler::getProfilingMetricName(ProfilingMetric::p75), "p75");
	EXPECT_EQ(profiler::getProfilingMetricName(ProfilingMetric::p90), "p90");
	EXPECT_EQ(profiler::getProfilingMetricName(ProfilingMetric::p95), "p95");
	EXPECT_EQ(profiler::getProfilingMetricName(ProfilingMetric::p99), "p99");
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
	for (int i = 0;i < taskCount; ++i)
	{
		if (auto runTime = pool.getQueuedDurationTimeUs(tasksIds[i]); runTime.has_value())
		{
			tasksRunTimes.push_back(runTime.value());
			std::cout << "Task " << tasksIds[i] << " run time: " << runTime.value() << std::endl;
		}
		else
			std::cerr << "No time for task " << tasksIds[i] << std::endl;
	}
	EXPECT_EQ(tasksRunTimes.size(), taskCount);
	std::cout << "tasksRunTimes size: " << tasksRunTimes.size() << std::endl;

	std::sort(tasksRunTimes.begin(), tasksRunTimes.end());
	std::cout << "Sorted times:" << std::endl;
	for (int i=0; i< tasksRunTimes.size();++i)
	{
		auto taskTime = tasksRunTimes[i];
		std::cout << "Index: " << i << ". Run time: " << taskTime << std::endl;
	}

	EXPECT_TRUE(pool.getQueuedMetric(ProfilingMetric::p50).has_value());
	EXPECT_EQ(tasksRunTimes[taskCount * 0.5], pool.getQueuedMetric(ProfilingMetric::p50).value());
	EXPECT_EQ(tasksRunTimes[taskCount * 0.75], pool.getQueuedMetric(ProfilingMetric::p75).value());
	EXPECT_EQ(tasksRunTimes[taskCount * 0.90], pool.getQueuedMetric(ProfilingMetric::p90).value());
	EXPECT_EQ(tasksRunTimes[taskCount * 0.95], pool.getQueuedMetric(ProfilingMetric::p95).value());
	EXPECT_EQ(tasksRunTimes[taskCount * 0.99], pool.getQueuedMetric(ProfilingMetric::p99).value());
}
