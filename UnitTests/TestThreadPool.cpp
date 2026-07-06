#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"

using namespace tpool;

TEST(TestThreadPool, TestPoolCreation)
{
	{
		ThreadPool pool(ThreadPoolSettings{.threadCount = 2, .queueType = TaskQueueType::SimplePriorityQueue });
		EXPECT_EQ(pool.getThreadsCount(), 2);
		EXPECT_EQ(pool.getQueueType(), TaskQueueType::SimplePriorityQueue);
	}

	{
		ThreadPool pool64(ThreadPoolSettings{ .threadCount = 64, .queueType = TaskQueueType::SimplePriorityQueue });
		EXPECT_EQ(pool64.getThreadsCount(), 64);
		EXPECT_EQ(pool64.getQueueType(), TaskQueueType::SimplePriorityQueue);
	}

	{
		ThreadPool poolDefault;
		EXPECT_EQ(poolDefault.getThreadsCount(), std::thread::hardware_concurrency());
		auto tpSettings = poolDefault.getSettings();
		EXPECT_EQ(tpSettings.threadCount, std::thread::hardware_concurrency());
		EXPECT_EQ(tpSettings.queueType, TaskQueueType::SimplePriorityQueue);
		EXPECT_EQ(poolDefault.getQueueType(), TaskQueueType::SimplePriorityQueue);
	}

	{
		ThreadPool poolGrowingPriority(ThreadPoolSettings{ .threadCount = 2, .queueType = TaskQueueType::GrowingPriorityQueue });
		EXPECT_EQ(poolGrowingPriority.getThreadsCount(), 2);
		auto tpSettings = poolGrowingPriority.getSettings();
		EXPECT_EQ(tpSettings.queueType, TaskQueueType::GrowingPriorityQueue);
		EXPECT_EQ(poolGrowingPriority.getQueueType(), TaskQueueType::GrowingPriorityQueue);
	}
}

TEST(TestThreadPool, TestPoolTaskPush)
{
	ThreadPool poolDefault;
	auto funcObj = [&]() {return;};
	Task task1(funcObj);

	EXPECT_EQ(poolDefault.getQueueSize(), 0);

	poolDefault.submit(task1);
	EXPECT_EQ(poolDefault.getQueueSize(), 1);

	Task task2(funcObj);
	poolDefault.submit(task2);
	EXPECT_EQ(poolDefault.getQueueSize(), 2);
}
