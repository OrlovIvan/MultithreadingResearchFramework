#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"
#include "tp/Settings.h"
#include <numeric>

using namespace tpool;
using namespace profiler;
using namespace common;

#ifdef _DEBUG
ProfilerState TPProfilerState = ProfilerState::Activated;
#else
ProfilerState TPProfilerState = ProfilerState::Deactivated;
#endif

TEST(TestThreadPool, TestThreadPoolCreation)
{
	{
		QueueSettings queueSettings{ .queueType = TaskQueueType::LockBased, .fifoPolicy = common::FIFOPolicy::baselineFIFO };
		ThreadPool pool(ThreadPoolSettings{ .threadCount = 2, .queueSettings = queueSettings });
		EXPECT_EQ(pool.getThreadsCount(), 2);
		EXPECT_EQ(pool.getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(pool.getFIFOPolicy(), common::FIFOPolicy::baselineFIFO);
		pool.shutdown();
	}

	{
		QueueSettings queueSettings{ .queueType = TaskQueueType::LockBased, .fifoPolicy = common::FIFOPolicy::baselineFIFO };
		ThreadPool pool(ThreadPoolSettings{ .threadCount = 64, .queueSettings = queueSettings });
		EXPECT_EQ(pool.getThreadsCount(), 64);
		EXPECT_EQ(pool.getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(pool.getFIFOPolicy(), common::FIFOPolicy::baselineFIFO);
		pool.shutdown();
	}

	{
		ThreadPool poolDefault;
		EXPECT_EQ(poolDefault.getThreadsCount(), std::thread::hardware_concurrency());
		auto tpSettings = poolDefault.getSettings();
		EXPECT_EQ(tpSettings.threadCount, std::thread::hardware_concurrency());
		EXPECT_EQ(tpSettings.queueSettings.queueType, TaskQueueType::LockBased);
		EXPECT_EQ(poolDefault.getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(poolDefault.getFIFOPolicy(), common::FIFOPolicy::baselineFIFO);
		poolDefault.shutdown();
	}

	/* {
		QueueSettings queueSettings{.queueType = TaskQueueType::SimplePriorityQueue };
		ThreadPool pool(ThreadPoolSettings{.threadCount = 2, .queueSettings = queueSettings });
		EXPECT_EQ(pool.getThreadsCount(), 2);
		EXPECT_EQ(pool.getQueueType(), TaskQueueType::SimplePriorityQueue);
		pool.shutdown();
	}

	{
		QueueSettings queueSettings{ .queueType = TaskQueueType::SimplePriorityQueue };
		ThreadPool pool64(ThreadPoolSettings{ .threadCount = 64, .queueSettings = queueSettings });
		EXPECT_EQ(pool64.getThreadsCount(), 64);
		EXPECT_EQ(pool64.getQueueType(), TaskQueueType::SimplePriorityQueue);
		pool64.shutdown();
	}

	{
		ThreadPool poolDefault;		
		EXPECT_EQ(poolDefault.getThreadsCount(), std::thread::hardware_concurrency());
		auto tpSettings = poolDefault.getSettings();
		EXPECT_EQ(tpSettings.threadCount, std::thread::hardware_concurrency());
		EXPECT_EQ(tpSettings.queueSettings.queueType, TaskQueueType::SimplePriorityQueue);
		EXPECT_EQ(poolDefault.getQueueType(), TaskQueueType::SimplePriorityQueue);
		poolDefault.shutdown();
	}

	{
		QueueSettings queueSettings{ .queueType = TaskQueueType::GrowingPriorityQueue, .priorityOneMaxQueueTimeMs = Milliseconds(50), .queueTimeLaw = TimerPriorityQueuedTimeLaw::Linear};
		ThreadPool poolGrowingPriority(ThreadPoolSettings{ .threadCount = 2, .queueSettings = queueSettings });
		EXPECT_EQ(poolGrowingPriority.getThreadsCount(), 2);
		auto tpSettings = poolGrowingPriority.getSettings();
		EXPECT_EQ(tpSettings.queueSettings.queueType, TaskQueueType::GrowingPriorityQueue);
		EXPECT_EQ(poolGrowingPriority.getQueueType(), TaskQueueType::GrowingPriorityQueue);
		poolGrowingPriority.shutdown();
	}*/
}

TEST(TestThreadPool, TestThreadPoolTaskPush)
{
	ThreadPool poolStopped(ThreadPoolSettings{ .startCondition = ThreadPoolCreationState::Suspended });
	auto funcObj = [&]() {return;};
	Task task1(0, funcObj);

	EXPECT_EQ(poolStopped.getQueueSize(), 0);

	poolStopped.submit(task1);
	EXPECT_EQ(poolStopped.getQueueSize(), 1);

	Task task2(0, funcObj);
	poolStopped.submit(task2);
	EXPECT_EQ(poolStopped.getQueueSize(), 2);
	poolStopped.startThreads();
	poolStopped.shutdown();
}

TEST(TestThreadPool, TestThreadPoolTaskRun)
{
	ThreadPool pool(ThreadPoolSettings{
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = ProfilerState::Activated });
	uint64_t val1{};
	uint64_t val2{};
	uint64_t val3{};
	uint64_t val4{};

	auto funcObj1 = [&]()
		{
		val1++;
		std::this_thread::sleep_for(Microseconds(50));
		};
	Task task1(0, funcObj1);
	pool.submit(task1);

	auto funcObj2 = [&]()
		{
			val2++;
			std::this_thread::sleep_for(Microseconds(50));
		};
	Task task2(0, funcObj2);
	pool.submit(task1);

	auto funcObj3 = [&]()
		{
			val3++;
			std::this_thread::sleep_for(Microseconds(50));
		};
	Task task3(0, funcObj3);
	pool.submit(task3);

	auto funcObj4 = [&]()
		{
			val4++;
			std::this_thread::sleep_for(Microseconds(50));
		};
	Task task4(0, funcObj4);
	pool.submit(task4);

	pool.startThreads();
	std::this_thread::sleep_for(Microseconds(100000));
	pool.shutdown();

	EXPECT_EQ(pool.getQueueSize(), 0);
	uint64_t res{};
	res += val1;
	res += val2;
	res += val3;
	res += val4;
	
	EXPECT_EQ(res, 4);
}

TEST(TestThreadPool, TestTaskIdSubmitted)
{
	auto funcObj = [&]()
		{
			std::this_thread::sleep_for(Milliseconds(100));
			return;
		};
	Task task1(0, funcObj);
	Task task1copy(task1);
	EXPECT_EQ(task1copy.getTaskId(), task1.getTaskId());

	ThreadPool pool(ThreadPoolSettings{
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = TPProfilerState
		});

	// here we expect the same ID returned and existing in task1
	auto task1Id = pool.submit(task1);
	{
		SCOPED_TRACE("Checking a task will have the same ID after submitting");
		EXPECT_NE(task1Id, 0);
		EXPECT_EQ(task1.getTaskId(), task1Id);
		auto taskState = pool.getTaskState(task1Id);
		EXPECT_TRUE(taskState.has_value());
		if(taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Queued));
	}

	// here we expect a returned ID after submit will be different from the initial one
	auto id1Copy = task1copy.getTaskId();
	auto task1CopyId = pool.submit(task1copy);
	{
		SCOPED_TRACE("Checking a task copy will have a different ID after submitting");
		EXPECT_NE(task1CopyId, 0);
		EXPECT_NE(task1copy.getTaskId(), id1Copy);
		auto taskState = pool.getTaskState(task1CopyId);
		EXPECT_TRUE(taskState.has_value());
		if (taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Queued));
	}

	pool.startThreads();
	{
		SCOPED_TRACE("Checking tasks state after running");

		std::this_thread::sleep_for(Milliseconds(50));
#ifdef _DEBUG
		EXPECT_EQ(pool.getSettings().profilerState, profiler::ProfilerState::Activated);
#endif
		if (auto task1StateOp = pool.getTaskState(task1Id); task1StateOp.has_value())
		{
			EXPECT_EQ(tpool::getStateName(task1StateOp.value()), tpool::getStateName(TaskState::Running));
		}

		if (auto task1CopyStateOp = pool.getTaskState(task1CopyId); task1CopyStateOp.has_value())
		{
			EXPECT_EQ(tpool::getStateName(task1CopyStateOp.value()), tpool::getStateName(TaskState::Running));
		}
	}
}

TEST(TestThreadPool, TestTaskFinishedAndFailed)
{
	auto funcObjThrow = [&]()
		{
			std::this_thread::sleep_for(Milliseconds(100));
			throw std::exception("Function failed");
		};
	auto funcObjSuccess = [&]()
		{
			std::this_thread::sleep_for(Milliseconds(100));
			return;
		};

	Task task1(0, funcObjThrow);
	Task task2(0, funcObjSuccess);

	ThreadPool pool(ThreadPoolSettings{
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = TPProfilerState });

	pool.submit(task1);
	{
		auto taskState = pool.getTaskState(task1.getTaskId());
		EXPECT_TRUE(taskState.has_value());
		if (taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Queued));
	}

	pool.submit(task2);
	{
		auto taskState = pool.getTaskState(task2.getTaskId());
		EXPECT_TRUE(taskState.has_value());
		if (taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Queued));
	}

	pool.startThreads();
	std::this_thread::sleep_for(Milliseconds(50));
	{
		auto task1State = pool.getTaskState(task1.getTaskId());
		auto task2State = pool.getTaskState(task2.getTaskId());
#ifdef _DEBUG
		EXPECT_TRUE(task1State.has_value());
		EXPECT_TRUE(task2State.has_value());
#endif
		if (task1State.has_value() && task2State.has_value())
		{
			EXPECT_EQ(tpool::getStateName(task1State.value()), tpool::getStateName(TaskState::Running));
			EXPECT_EQ(tpool::getStateName(task2State.value()), tpool::getStateName(TaskState::Running));
		}
	}

	pool.shutdown();

	{
		auto task1State = pool.getTaskState(task1.getTaskId());
		auto task2State = pool.getTaskState(task2.getTaskId());
#ifdef _DEBUG
		EXPECT_TRUE(task1State.has_value());
		EXPECT_TRUE(task2State.has_value());
#endif
		if (task1State.has_value() && task2State.has_value())
		{
			EXPECT_EQ(tpool::getStateName(task1State.value()), tpool::getStateName(TaskState::Failed));
			EXPECT_EQ(tpool::getStateName(task2State.value()), tpool::getStateName(TaskState::Finished));
		}
	}
}

TEST(TestThreadPool, TestCancelTask)
{
	auto funcObj = [&]()
		{
			std::this_thread::sleep_for(Milliseconds(100));
		};
	auto funcObj2 = [&]()
		{
			std::this_thread::sleep_for(Milliseconds(100));
			return;
		};

	Task task1(0, funcObj);
	Task task2(0, funcObj2);

	ThreadPool pool(ThreadPoolSettings{
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = TPProfilerState });

	pool.submit(task1);
	{
		SCOPED_TRACE("Check Task 1 Queued");
		auto taskState = pool.getTaskState(task1.getTaskId());
		EXPECT_TRUE(taskState.has_value());
		if (taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Queued));
		else
			std::cout << "Task " << task1.getTaskId() << " error" << std::endl;
	}

	pool.submit(task2);
	{
		SCOPED_TRACE("Check Task 2 Queued");
		auto taskState = pool.getTaskState(task2.getTaskId());
		EXPECT_TRUE(taskState.has_value());
		if (taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Queued));
		else
			std::cout << "Task " << task2.getTaskId() << " error" << std::endl;
	}

	pool.cancelTask(task2.getTaskId());
	{
		SCOPED_TRACE("Check Task 2 Cancelled");
		EXPECT_EQ(tpool::getStateName(pool.getTaskState(task1.getTaskId()).value()), tpool::getStateName(TaskState::Queued));
		auto taskState = pool.getTaskState(task2.getTaskId());
		EXPECT_TRUE(taskState.has_value());
		if (taskState.has_value())
			EXPECT_EQ(tpool::getStateName(taskState.value()), tpool::getStateName(TaskState::Cancelled));
		else
			std::cout << "Task " << task2.getTaskId() << " error" << std::endl;
	}

	pool.startThreads();
	std::this_thread::sleep_for(Milliseconds(50));
	pool.shutdown();

	{
		SCOPED_TRACE("Check Task 1 is not in the queue (completed)");
		
		auto taskState1 = pool.getTaskState(task1.getTaskId());
#ifdef _DEBUG
		EXPECT_TRUE(taskState1.has_value());
#endif
		if(taskState1.has_value())
			EXPECT_EQ(tpool::getStateName(taskState1.value()), tpool::getStateName(TaskState::Finished));

		auto taskState2 = pool.getTaskState(task2.getTaskId());
#ifdef _DEBUG
		EXPECT_TRUE(taskState2.has_value());
#endif
		if (taskState2.has_value())
			EXPECT_EQ(tpool::getStateName(taskState2.value()), tpool::getStateName(TaskState::Cancelled));
	}
}

void proc(void)
{
	using namespace std::chrono_literals;
	std::this_thread::sleep_for(1s);
}

TEST(TestThreadPool, DISABLED_CPUThreadAffinity)
{
	Task task1(0, proc);
	Task task2(0, proc);
	Task task3(0, proc);
	Task task4(0, proc);
	Task task5(0, proc);
	Task task6(0, proc);
	Task task7(0, proc);
	Task task8(0, proc);

	{
		SCOPED_TRACE("Creating ThreadPool with threads affinity 8 threads");
		ThreadPool pool(ThreadPoolSettings{ .startCondition = ThreadPoolCreationState::Running, .affinity = ThreadsAffinity::Affinity });

		pool.submit(task1);
		pool.submit(task2);
		pool.submit(task3);
		pool.submit(task4);
		pool.submit(task5);
		pool.submit(task6);
		pool.submit(task7);
		pool.submit(task8);

		pool.shutdown();
		EXPECT_TRUE(pool.isAffnitySet());
	}

	{
		SCOPED_TRACE("Creating ThreadPool with threads affinity 4 threads");
		ThreadPool pool(ThreadPoolSettings{.threadCount = 4, .startCondition = ThreadPoolCreationState::Running, .affinity = ThreadsAffinity::Affinity });

		pool.submit(task1);
		pool.submit(task2);
		pool.submit(task3);
		pool.submit(task4);

		pool.shutdown();
		EXPECT_TRUE(pool.isAffnitySet());
	}

	{
		SCOPED_TRACE("Creating ThreadPool with 0 threads");
		ThreadPool pool(ThreadPoolSettings{ .threadCount = 0, .startCondition = ThreadPoolCreationState::Running, .affinity = ThreadsAffinity::Affinity });

		pool.shutdown();
		EXPECT_FALSE(pool.isAffnitySet());
	}

	{
		SCOPED_TRACE("Creating ThreadPool with threads affinity. Expect affinity setting error");
		std::cout << "Error is expected here: " << std::endl;
		ThreadPool pool(ThreadPoolSettings{.threadCount = 10,.startCondition = ThreadPoolCreationState::Running, .affinity = ThreadsAffinity::Affinity });
		pool.shutdown();
		EXPECT_FALSE(pool.isAffnitySet());
	}
}

TEST(TestThreadPool, TestTaskWithResult)
{
	auto funcObj = [&](double a, double b)
		{
			return a+b;
		};
	double a = 1.0;
	auto [task1, task1ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//1,2
	auto [task2, task2ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//3,4
	auto [task3, task3ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//5,6
	auto [task4, task4ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//7,8
	auto [task5, task5ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//9,10
	auto [task6, task6ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//11,12
	auto [task7, task7ResultFuture] = tpool::makeTaskWithResult(0, funcObj, a++, a++);	//13,14

	ThreadPool pool(ThreadPoolSettings{
		.startCondition = ThreadPoolCreationState::Suspended,
		.profilerState = TPProfilerState });

	pool.submit(task1);
	pool.submit(task2);
	pool.submit(task3);
	pool.submit(task4);
	pool.submit(task5);
	pool.submit(task6);
	pool.submit(task7);
	pool.startThreads();
	std::this_thread::sleep_for(Milliseconds(10));

	EXPECT_DOUBLE_EQ(task1ResultFuture.get(), 3.0);
	EXPECT_DOUBLE_EQ(task1.getResultFuture<double>().get(), 3.0);

	EXPECT_DOUBLE_EQ(task2ResultFuture.get(), 7.0);
	EXPECT_DOUBLE_EQ(task2.getResultFuture<double>().get(), 7.0);

	EXPECT_DOUBLE_EQ(task3ResultFuture.get(), 11.0);
	EXPECT_DOUBLE_EQ(task3.getResultFuture<double>().get(), 11.0);

	EXPECT_DOUBLE_EQ(task4ResultFuture.get(), 15.0);
	EXPECT_DOUBLE_EQ(task4.getResultFuture<double>().get(), 15.0);

	EXPECT_DOUBLE_EQ(task5ResultFuture.get(), 19.0);
	EXPECT_DOUBLE_EQ(task5.getResultFuture<double>().get(), 19.0);

	EXPECT_DOUBLE_EQ(task6ResultFuture.get(), 23.0);
	EXPECT_DOUBLE_EQ(task6.getResultFuture<double>().get(), 23.0);

	EXPECT_DOUBLE_EQ(task7ResultFuture.get(), 27.0);
	EXPECT_DOUBLE_EQ(task7.getResultFuture<double>().get(), 27.0);
}