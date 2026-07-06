#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"

using namespace tpool;

TEST(TestThreadPool, TestThreadPoolCreation)
{
	{
		ThreadPool pool(ThreadPoolSettings{.threadCount = 2, .queueType = TaskQueueType::SimplePriorityQueue });		
		EXPECT_EQ(pool.getThreadsCount(), 2);
		EXPECT_EQ(pool.getQueueType(), TaskQueueType::SimplePriorityQueue);
		pool.shutdown();
	}

	{
		ThreadPool pool64(ThreadPoolSettings{ .threadCount = 64, .queueType = TaskQueueType::SimplePriorityQueue });		
		EXPECT_EQ(pool64.getThreadsCount(), 64);
		EXPECT_EQ(pool64.getQueueType(), TaskQueueType::SimplePriorityQueue);
		pool64.shutdown();
	}

	{
		ThreadPool poolDefault;		
		EXPECT_EQ(poolDefault.getThreadsCount(), std::thread::hardware_concurrency());
		auto tpSettings = poolDefault.getSettings();
		EXPECT_EQ(tpSettings.threadCount, std::thread::hardware_concurrency());
		EXPECT_EQ(tpSettings.queueType, TaskQueueType::SimplePriorityQueue);
		EXPECT_EQ(poolDefault.getQueueType(), TaskQueueType::SimplePriorityQueue);
		poolDefault.shutdown();
	}

	{
		ThreadPool poolGrowingPriority(ThreadPoolSettings{ .threadCount = 2, .queueType = TaskQueueType::GrowingPriorityQueue });
		EXPECT_EQ(poolGrowingPriority.getThreadsCount(), 2);
		auto tpSettings = poolGrowingPriority.getSettings();
		EXPECT_EQ(tpSettings.queueType, TaskQueueType::GrowingPriorityQueue);
		EXPECT_EQ(poolGrowingPriority.getQueueType(), TaskQueueType::GrowingPriorityQueue);
		poolGrowingPriority.shutdown();
	}
}

TEST(TestThreadPool, TestThreadPoolTaskPush)
{
	ThreadPool poolStopped(ThreadPoolSettings{ .startImmediate = false });
	auto funcObj = [&]() {return;};
	Task task1(funcObj);

	EXPECT_EQ(poolStopped.getQueueSize(), 0);

	poolStopped.submit(task1);
	EXPECT_EQ(poolStopped.getQueueSize(), 1);

	Task task2(funcObj);
	poolStopped.submit(task2);
	EXPECT_EQ(poolStopped.getQueueSize(), 2);
	poolStopped.startThreads();
	poolStopped.shutdown();
}

TEST(TestThreadPool, TestThreadPoolTaskRun)
{
	ThreadPool poolDefault;
	std::atomic<int> value = 0;
	auto funcObj = [&]() {value.fetch_add(1);};
	Task task(funcObj);
	for (int i = 0;i < 10;++i)
	{
		poolDefault.submit(task);
	}

	std::this_thread::sleep_for(Microseconds(10000));
	poolDefault.shutdown();

	EXPECT_EQ(poolDefault.getQueueSize(), 0);
	EXPECT_EQ(value, 10);

}
