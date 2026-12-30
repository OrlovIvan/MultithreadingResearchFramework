#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace common;
using namespace profiler;

void checkTaskDescription(BaseTaskQueuePtr queue)
{
	auto funcObj = [&]() {return;};
	Task task(0, funcObj);
	TaskID id = task.getTaskId();

	EXPECT_EQ(queue->size(), 0);

	queue->push(std::move(task));
	EXPECT_EQ(queue->size(), 1);

	auto opTask = queue->pop();
	EXPECT_TRUE(opTask.has_value());
	if (opTask.has_value())
	{
		EXPECT_EQ(opTask.value().getTaskId(), id);
		EXPECT_EQ(opTask.value().getState(), TaskState::Queued);
	}

	Task task1(0, funcObj);
	TaskID id1 = task1.getTaskId();
	queue->push(std::move(task1));
	EXPECT_EQ(queue->size(), 1);
	queue->erase(id1);

	auto taskState = queue->getTaskState(id1);
	EXPECT_TRUE(taskState.has_value());
	if (taskState.has_value())
	{
		EXPECT_EQ(taskState.value(), TaskState::Cancelled);
	}

	auto opTask1 = queue->pop();
	EXPECT_TRUE(opTask1.has_value());
	if (opTask1.has_value())
	{
		EXPECT_EQ(opTask1.value().getTaskId(), id1);
		EXPECT_EQ(opTask1.value().getState(), TaskState::Cancelled);
	}
}

TEST(TestQueue, TestTaskDescription)
{
	{
		SCOPED_TRACE("LockBased queue");
		QueueSettings queueSettings{ .queueType = TaskQueueType::LockBased };
		BaseTaskQueuePtrVector queueVec;
		createQueue(queueVec, queueSettings, 2);
		EXPECT_FALSE(queueVec.empty());

		//BaselineFIFO policy (default value) should create only 1 queue on index 0
		EXPECT_EQ(queueVec[0]->getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(queueVec[0]->getPolicy(), FIFOPolicy::baselineFIFO);	// check default value
		checkTaskDescription(queueVec[0]);
	}

	{
		SCOPED_TRACE("2 LockBased queues on FIFOPolicy::manyQueues");
		QueueSettings queueSettings{ .queueType = TaskQueueType::LockBased, .fifoPolicy = FIFOPolicy::eachWorkerFIFO };
		BaseTaskQueuePtrVector queueVec;
		createQueue(queueVec, queueSettings, 2);
		EXPECT_EQ(queueVec.size(), 2);

		//BaselineFIFO policy (default value) should create only 1 queue on index 0
		EXPECT_EQ(queueVec[0]->getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(queueVec[0]->getPolicy(), FIFOPolicy::eachWorkerFIFO);	// check default value
		checkTaskDescription(queueVec[0]);

		EXPECT_EQ(queueVec[1]->getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(queueVec[1]->getPolicy(), FIFOPolicy::eachWorkerFIFO);	// check default value
		checkTaskDescription(queueVec[1]);
	}
	
	{
		SCOPED_TRACE("LockFreeBased queue");
		QueueSettings queueSettings{ .queueType = TaskQueueType::LockFreeBased };
		BaseTaskQueuePtrVector queueVec;
		createQueue(queueVec, queueSettings, 2);
		EXPECT_EQ(queueVec[0]->getQueueType(), TaskQueueType::LockFreeBased);
		EXPECT_EQ(queueVec[0]->getPolicy(), FIFOPolicy::baselineFIFO);	// check default value
		checkTaskDescription(queueVec[0]);
	}
}

void createAndSubmitTasks(ThreadPool& pool, std::vector<TaskID>& tasksIds, uint16_t taskCount)
{
	for (auto i = 0;i < taskCount;++i)
	{
		auto funcObj = [&]()
			{
				std::this_thread::sleep_for(Microseconds(50));
			};
		Task task(0, funcObj);
		pool.submit(task);
		tasksIds.push_back(task.getTaskId());
	}
}

/*
* Activated Profiler may increase work time up to 6 times more.
* Use it only for debug purpose
*/
#ifdef _DEBUG
ProfilerState profilerState = ProfilerState::Activated;
const uint16_t longTestTaskCount = 1500;					// less tasks for faster testing
const int queueTestCycleCount = 2;							// less cycles per queue
#else
ProfilerState profilerState = ProfilerState::Deactivated;
const uint16_t longTestTaskCount = 5000;					// more tasks for deeper testing
const int queueTestCycleCount = 4;							// more cycles per queue
#endif

void checkAllTasksCompleted(ThreadPool& pool, std::vector<TaskID>& tasksIds)
{
#ifdef _DEBUG
	EXPECT_EQ(pool.getSettings().profilerState, profiler::ProfilerState::Activated);
#endif
	if (pool.getSettings().profilerState == profiler::ProfilerState::Activated)
	{
		for (TaskID id : tasksIds)
		{
			if (auto stateOp = pool.getTaskState(id); stateOp.has_value())
			{
				EXPECT_EQ(stateOp.value(), TaskState::Finished);
			}
		}
	}
}

TEST(TestLockBasedQueue, TestTasksCompletion)
{
	{
		SCOPED_TRACE("LockBased suspended. 8 workers. Capacity 128, 100 tasks");
		QueueSettings queueSettings{
		.queueType = TaskQueueType::LockBased,
		.capacity = 128 };

		ThreadPool pool(ThreadPoolSettings{
			.queueSettings = queueSettings,
			.startCondition = ThreadPoolCreationState::Suspended,
			.profilerState = profilerState });
		std::vector<TaskID> tasksIds;

		const uint16_t taskCount = 100;
		createAndSubmitTasks(pool, tasksIds, taskCount);

		pool.startThreads();
		std::this_thread::sleep_for(Milliseconds(1000));
		pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

		checkAllTasksCompleted(pool, tasksIds);
	}
	
	{
		SCOPED_TRACE("LockBased running. 8 workers. Capacity 128, 300 tasks");
		QueueSettings queueSettings{
		.queueType = TaskQueueType::LockBased,
		.capacity = 128 };

		ThreadPool pool(ThreadPoolSettings{
			.queueSettings = queueSettings,
			.startCondition = ThreadPoolCreationState::Running,
			.profilerState = profilerState });
		std::vector<TaskID> tasksIds;

		const uint16_t taskCount = 300;
		createAndSubmitTasks(pool, tasksIds, taskCount);

		pool.startThreads();
		std::this_thread::sleep_for(Milliseconds(1000));
		pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

		checkAllTasksCompleted(pool, tasksIds);
	}

	{
		for (int i = 0;i < queueTestCycleCount;++i)
		{
			std::cout << "attempt " << i+1 << std::endl;
			SCOPED_TRACE("LockBased running. 128 workers. Capacity 1024, 5000 tasks");
			QueueSettings queueSettings{
			.queueType = TaskQueueType::LockBased,
			.capacity = 1024 };

			ThreadPool pool(ThreadPoolSettings{
				.threadCount = 128,
				.queueSettings = queueSettings,
				.startCondition = ThreadPoolCreationState::Running,
			.profilerState = profilerState });
			std::vector<TaskID> tasksIds;

			createAndSubmitTasks(pool, tasksIds, longTestTaskCount);

			pool.startThreads();
			std::this_thread::sleep_for(Milliseconds(1000));
			pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

			checkAllTasksCompleted(pool, tasksIds);
		}
	}
}

TEST(TestLockFreeBasedQueue, TestTasksCompletion)
{
	{
		SCOPED_TRACE("LockFreeBased suspended. 8 workers. Capacity 128, 100 tasks");
		QueueSettings queueSettings{
		.queueType = TaskQueueType::LockFreeBased,
		.capacity = 128 };

		ThreadPool pool(ThreadPoolSettings{
			.queueSettings = queueSettings,
			.startCondition = ThreadPoolCreationState::Suspended,
			.profilerState = profilerState });
		std::vector<TaskID> tasksIds;

		const uint16_t taskCount = 100;
		createAndSubmitTasks(pool, tasksIds, taskCount);

		pool.startThreads();
		std::this_thread::sleep_for(Milliseconds(1000));
		pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

		checkAllTasksCompleted(pool, tasksIds);
	}

	{
		SCOPED_TRACE("LockFreeBased running. 8 workers. Capacity 128, 300 tasks");
		QueueSettings queueSettings{
		.queueType = TaskQueueType::LockFreeBased,
		.capacity = 128 };

		ThreadPool pool(ThreadPoolSettings{
			.queueSettings = queueSettings,
			.startCondition = ThreadPoolCreationState::Running,
			.profilerState = profilerState });
		std::vector<TaskID> tasksIds;

		const uint16_t taskCount = 300;
		createAndSubmitTasks(pool, tasksIds, taskCount);

		pool.startThreads();
		std::this_thread::sleep_for(Milliseconds(1000));
		pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

		checkAllTasksCompleted(pool, tasksIds);
	}

	{
		for (int i = 0;i < queueTestCycleCount;++i)
		{
			std::cout << "attempt " << i+1 << std::endl;
			SCOPED_TRACE("LockFreeBased running. 128 workers. Capacity 1024, 5000 tasks");
			QueueSettings queueSettings{
			.queueType = TaskQueueType::LockFreeBased,
			.capacity = 1024 };

			ThreadPool pool(ThreadPoolSettings{
				.threadCount = 128,
				.queueSettings = queueSettings,
				.startCondition = ThreadPoolCreationState::Running,
				.profilerState = profilerState });
			std::vector<TaskID> tasksIds;

			createAndSubmitTasks(pool, tasksIds, longTestTaskCount);

			pool.startThreads();
			std::this_thread::sleep_for(Milliseconds(1000));
			pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

			checkAllTasksCompleted(pool, tasksIds);
		}
	}
}