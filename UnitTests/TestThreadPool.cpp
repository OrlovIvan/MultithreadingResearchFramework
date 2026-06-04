#include "pch.h"
#include "tp/ThreadPool.h"

TEST(TestThreadPool, TestPoolCreation)
{
	tpool::ThreadPool pool(2);
	EXPECT_EQ(pool.getThreadsCount(), 2);

	tpool::ThreadPool pool64(64);
	EXPECT_EQ(pool64.getThreadsCount(), 64);

	tpool::ThreadPool poolSystem;
	EXPECT_EQ(poolSystem.getThreadsCount(), std::thread::hardware_concurrency());
}
