#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"
#include "tp/Settings.h"
#include "tp/TimerPriorityQueue.h"

using namespace tpool;
using namespace common;

TEST(TestGrowingPriorityQueue, TestTaskDescription)
{
	QueueSettings queueSettings{ .queueType = TaskQueueType::GrowingPriorityQueue};
	BaseTaskQueuePtr queue;
	createQueue(queue, queueSettings);
	EXPECT_EQ(queue->getQueueType(), TaskQueueType::GrowingPriorityQueue);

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
	
	EXPECT_EQ(queue->getTaskState(id1), TaskState::Cancelled);

	auto opTask1 = queue->pop();
	EXPECT_TRUE(opTask1.has_value());
	if (opTask1.has_value())
	{
		EXPECT_EQ(opTask1.value().getTaskId(), id1);
		EXPECT_EQ(opTask1.value().getState(), TaskState::Cancelled);
	}
}

TEST(TestTimerPriorityQueue, testQueueCreation)
{
	TimerPriorityQueue queue(Milliseconds(10), TimerPriorityQueuedTimeLaw::Quadratic);
	EXPECT_TRUE(queue.empty());
	EXPECT_EQ(queue.getPriorityOneQueueTimeMs(), Milliseconds(10));
	EXPECT_EQ(queue.getPriorityTimeLaw(), TimerPriorityQueuedTimeLaw::Quadratic);

	const size_t taskCount = 10;
	for (int i = 0;i < taskCount;++i)
	{
		auto funcObj = [&]()
			{
				std::this_thread::sleep_for(Microseconds(50));
			};
		Task task(funcObj, 0);
		queue.push(std::move(task));
	}

	auto funcObj = [&]()
		{
			std::this_thread::sleep_for(Microseconds(50));
		};
	Task taskPrio1(funcObj, 1);
	queue.push(std::move(taskPrio1));
	Task taskPrio2(funcObj, 2);
	queue.push(std::move(taskPrio2));

	EXPECT_EQ(queue.size(0), 10);
	EXPECT_EQ(queue.size(1), 1);
	EXPECT_EQ(queue.size(2), 1);
}