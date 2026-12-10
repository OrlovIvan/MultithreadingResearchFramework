#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace common;

void checkTaskDescription(BaseTaskQueuePtr queue)
{
	auto funcObj = [&]() {return;};
	Task task(funcObj);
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

	Task task1(funcObj);
	TaskID id1 = task1.getTaskId();
	queue->push(std::move(task1));
	EXPECT_EQ(queue->size(), 1);
	queue->erase(id1);

	//EXPECT_EQ(queue->getTaskState(id1), TaskState::Cancelled);
	auto taskState = queue->getTaskStateOp(id1);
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
		BaseTaskQueuePtr queue;
		createQueue(queue, queueSettings);
		EXPECT_EQ(queue->getQueueType(), TaskQueueType::LockBased);
		EXPECT_EQ(queue->getPolicy(), FIFOPolicy::baselineFIFO);	// check default value
		checkTaskDescription(queue);
	}
	
	{
		SCOPED_TRACE("LockFreeBased queue");
		QueueSettings queueSettings{ .queueType = TaskQueueType::LockFreeBased };
		BaseTaskQueuePtr queue;
		createQueue(queue, queueSettings);
		EXPECT_EQ(queue->getQueueType(), TaskQueueType::LockFreeBased);
		EXPECT_EQ(queue->getPolicy(), FIFOPolicy::baselineFIFO);	// check default value
		checkTaskDescription(queue);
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
		Task task(funcObj);
		pool.submit(task);
		tasksIds.push_back(task.getTaskId());
	}
}

void checkAllTasksCompleted(ThreadPool& pool, std::vector<TaskID>& tasksIds)
{
	for (TaskID id : tasksIds)
	{
		// TODO: make a method to check all tasks are finished
		//EXPECT_EQ(pool.getTaskState(id), TaskState::Finished);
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
			.startCondition = ThreadPoolCreationState::Suspended });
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
			.startCondition = ThreadPoolCreationState::Running });
		std::vector<TaskID> tasksIds;

		const uint16_t taskCount = 300;
		createAndSubmitTasks(pool, tasksIds, taskCount);

		pool.startThreads();
		std::this_thread::sleep_for(Milliseconds(1000));
		pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

		checkAllTasksCompleted(pool, tasksIds);
	}

	{
		const int cycleCount = 1;
		for (int i = 0;i < cycleCount;++i)
		{
			std::cout << "attempt " << i << std::endl;
			SCOPED_TRACE("LockBased running. 128 workers. Capacity 1024, 5000 tasks");
			QueueSettings queueSettings{
			.queueType = TaskQueueType::LockBased,
			.capacity = 1024 };

			ThreadPool pool(ThreadPoolSettings{
				.threadCount = 128,
				.queueSettings = queueSettings,
				.startCondition = ThreadPoolCreationState::Running });
			std::vector<TaskID> tasksIds;

			const uint16_t taskCount = 5000;
			createAndSubmitTasks(pool, tasksIds, taskCount);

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
			.startCondition = ThreadPoolCreationState::Suspended });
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
			.startCondition = ThreadPoolCreationState::Running });
		std::vector<TaskID> tasksIds;

		const uint16_t taskCount = 300;
		createAndSubmitTasks(pool, tasksIds, taskCount);

		pool.startThreads();
		std::this_thread::sleep_for(Milliseconds(1000));
		pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

		checkAllTasksCompleted(pool, tasksIds);
	}

	{
		const int cycleCount = 1;
		for (int i = 0;i < cycleCount;++i)
		{
			std::cout << "attempt " << i << std::endl;
			SCOPED_TRACE("LockFreeBased running. 128 workers. Capacity 1024, 5000 tasks");
			QueueSettings queueSettings{
			.queueType = TaskQueueType::LockFreeBased,
			.capacity = 1024 };

			ThreadPool pool(ThreadPoolSettings{
				.threadCount = 128,
				.queueSettings = queueSettings,
				.startCondition = ThreadPoolCreationState::Running });
			std::vector<TaskID> tasksIds;

			const uint16_t taskCount = 5000;
			createAndSubmitTasks(pool, tasksIds, taskCount);

			pool.startThreads();
			std::this_thread::sleep_for(Milliseconds(1000));
			pool.shutdown(ShutdownWaitPolicy::WaitForEmptyQueue);

			checkAllTasksCompleted(pool, tasksIds);
		}
	}
}