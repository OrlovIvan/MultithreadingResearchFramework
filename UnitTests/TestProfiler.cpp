#include "pch.h"
#include "tp/Task.h"
#include "profiler/Profiler.h"
#include "tp/ThreadPool.h"
#include "logger/Logger.h"

using namespace tpool;
using namespace profiler;
using namespace common;
using namespace loggerNS;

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

void fillPool(ThreadPool& pool, std::vector<TaskID>& tasksIds, size_t taskCount)
{
	for (auto i = 0;i < taskCount;++i)
	{
		auto funcObj = [&]()
			{
				std::this_thread::sleep_for(Microseconds(50));
			};
		Task task(0, funcObj);
		int count{10};				// we will make 10 attempts to submit a task to a queue
		while (count--)
		{
			if (pool.submit(task))
			{
				tasksIds.push_back(task.getTaskId());
				break;
			}
			else if(count == 0)
			{
				std::cout << "Task submitting error!" << std::endl;
			}
		}
	}
}

void validateMetricsResults(ThreadPool& pool, std::vector<TaskID>& tasksIds, size_t taskCount)
{
	std::vector<Microseconds> tasksQueuedTimes;
	for (auto i = 0;i < taskCount; ++i)
	{
		if (auto queuedTime = pool.getQueuedDurationTimeUs(tasksIds[i]); queuedTime.has_value())
		{
			tasksQueuedTimes.push_back(queuedTime.value());
		}
		else
		{
			if (!queuedTime.error().has_value())
				std::cerr << "No time for task " << tasksIds[i] << std::endl;
			std::cout << "Task " << tasksIds[i] << " Queued time. Not finished: " << queuedTime.error().value() << std::endl;
		}
	}
	EXPECT_EQ(tasksQueuedTimes.size(), taskCount);

	std::sort(tasksQueuedTimes.begin(), tasksQueuedTimes.end());
	for (auto i = 0; i < tasksQueuedTimes.size();++i)
	{
		auto taskTime = tasksQueuedTimes[i];
	}

	EXPECT_TRUE(pool.getQueuedMetric(ProfilingMetric::p50).has_value());
	EXPECT_EQ(tasksQueuedTimes[taskCount * 0.5], pool.getQueuedMetric(ProfilingMetric::p50).value());
	EXPECT_EQ(tasksQueuedTimes[taskCount * 0.75], pool.getQueuedMetric(ProfilingMetric::p75).value());
	EXPECT_EQ(tasksQueuedTimes[taskCount * 0.90], pool.getQueuedMetric(ProfilingMetric::p90).value());
	EXPECT_EQ(tasksQueuedTimes[taskCount * 0.95], pool.getQueuedMetric(ProfilingMetric::p95).value());
	EXPECT_EQ(tasksQueuedTimes[taskCount * 0.99], pool.getQueuedMetric(ProfilingMetric::p99).value());
}

TEST(TestProfiler, TestMetrics)
{
	QueueSettings queueSettings{
		.queueType = TaskQueueType::LockBased,
		.capacity = 128 };

	ThreadPool pool(ThreadPoolSettings{
		.queueSettings = queueSettings,
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = ProfilerState::Activated });
	std::vector<TaskID> tasksIds;

	const size_t taskCount = 100;
	fillPool(pool, tasksIds, taskCount);

	pool.startThreads();
	std::this_thread::sleep_for(Milliseconds(1000));
	pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

	validateMetricsResults(pool, tasksIds, taskCount);
#ifdef _DEBUG
	std::cout << "Max queue size = " << pool.getMaxQueueSize() << std::endl;
#endif
}

TEST(TestProfiler, TestMetricsAtomicQueue)
{
	QueueSettings queueSettings{
		.queueType = TaskQueueType::LockFreeBased,
		.capacity = 128 };

	ThreadPool pool(ThreadPoolSettings{
		.queueSettings = queueSettings,
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = ProfilerState::Activated });
	std::vector<TaskID> tasksIds;

	const size_t taskCount = 100;
	fillPool(pool, tasksIds, taskCount);

	pool.startThreads();
	std::this_thread::sleep_for(Milliseconds(1000));
	pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

	validateMetricsResults(pool, tasksIds, taskCount);
#ifdef _DEBUG
	std::cout << "Max queue size = " << pool.getMaxQueueSize() << std::endl;
#endif
}

TEST(TestProfiler, TestMetricsRunningPool)
{
	QueueSettings queueSettings{
		.queueType = TaskQueueType::LockBased,
		.capacity = 128 };

	ThreadPool pool(ThreadPoolSettings{
		.queueSettings = queueSettings,
		.startCondition = ThreadPoolCreationState::Running,
		.profilerState = ProfilerState::Activated });
	std::vector<TaskID> tasksIds;

	const size_t taskCount = 500;
	fillPool(pool, tasksIds, taskCount);

	pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

	validateMetricsResults(pool, tasksIds, taskCount);
#ifdef _DEBUG
	std::cout << "Max queue size = " << pool.getMaxQueueSize() << std::endl;
#endif
}

TEST(TestProfiler, TestMetricsRunningPoolAtomicQueue)
{
	QueueSettings queueSettings{ 
		.queueType = TaskQueueType::LockFreeBased,
		.capacity = 128 };

	ThreadPool pool(ThreadPoolSettings{
		.queueSettings = queueSettings,
		.startCondition = ThreadPoolCreationState::Running,
		.profilerState = ProfilerState::Activated });

	std::vector<TaskID> tasksIds;

	const size_t taskCount = 500;
	fillPool(pool, tasksIds, taskCount);

	pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

	validateMetricsResults(pool, tasksIds, taskCount);
#ifdef _DEBUG
	std::cout << "Max queue size = " << pool.getMaxQueueSize() << std::endl;
#endif
}