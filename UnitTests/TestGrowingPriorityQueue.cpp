#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"
#include "tp/TimerPriorityQueue.h"

using namespace tpool;
using namespace common;

TEST(TestGrowingPriorityQueue, DISABLED_TestTaskDescription)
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

TEST(TestTimerPriorityQueue, DISABLED_testQueueCreation)
{
	TimerPriorityQueue queue(Milliseconds(10), TimerPriorityQueuedTimeLaw::Quadratic);
	EXPECT_TRUE(queue.empty());
	EXPECT_EQ(queue.getPriorityOneQueueTimeMs(), Milliseconds(10));
	EXPECT_EQ(queue.getPriorityTimeLaw(), TimerPriorityQueuedTimeLaw::Quadratic);
}

TEST(TestTimerPriorityQueue, DISABLED_testQueueFunctions)
{
	Milliseconds maxQueuedTime(200);
	TimerPriorityQueue queue(maxQueuedTime, TimerPriorityQueuedTimeLaw::Quadratic);
	EXPECT_TRUE(queue.empty());
	EXPECT_EQ(queue.getPriorityOneQueueTimeMs(), maxQueuedTime);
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
	TaskID taskPrio1Id = taskPrio1.getTaskId();
	queue.push(std::move(taskPrio1));

	Task taskPrio2(funcObj, 2);
	TaskID taskPrio2Id = taskPrio2.getTaskId();
	queue.push(std::move(taskPrio2));

	EXPECT_FALSE(queue.empty());
	EXPECT_EQ(queue.size(0), 10);
	EXPECT_EQ(queue.size(1), 1);
	EXPECT_EQ(queue.size(2), 1);

	auto opPoppedTask1 = queue.pop();
	EXPECT_TRUE(opPoppedTask1.has_value());
	EXPECT_EQ(opPoppedTask1.value().getPriority(), 0);
	EXPECT_TRUE(opPoppedTask1.value().getTaskId() < taskPrio1Id);
	EXPECT_EQ(queue.size(0), 9);
	EXPECT_EQ(queue.size(1), 1);
	EXPECT_EQ(queue.size(2), 1);

	// wait for 200 ms to let taskPrio1 reach its maximum queued time and be moved to priority 0 queue after popping operation
	std::this_thread::sleep_for(Milliseconds(200));
	auto opPoppedTask2 = queue.pop();
	EXPECT_TRUE(opPoppedTask2.has_value());
	EXPECT_EQ(opPoppedTask2.value().getPriority(), 0);
	EXPECT_TRUE(opPoppedTask2.value().getTaskId() < taskPrio1Id);
	EXPECT_EQ(queue.size(0), 9);
	EXPECT_EQ(queue.size(1), 0);
	EXPECT_EQ(queue.size(2), 1);

	// wait for 10 ms more and expect no changes for queue with priority 2
	std::this_thread::sleep_for(Milliseconds(10));
	auto opPoppedTask3 = queue.pop();
	EXPECT_TRUE(opPoppedTask3.has_value());
	EXPECT_EQ(opPoppedTask3.value().getPriority(), 0);
	EXPECT_TRUE(opPoppedTask3.value().getTaskId() < taskPrio1Id);
	EXPECT_EQ(queue.size(0), 8);
	EXPECT_EQ(queue.size(1), 0);
	EXPECT_EQ(queue.size(2), 1);

	// wait for 800 ms to let taskPrio1 reach its maximum queued time and be moved to priority 0 queue after popping operation
	std::this_thread::sleep_for(Milliseconds(800));
	auto opPoppedTask4 = queue.pop();
	EXPECT_TRUE(opPoppedTask4.has_value());
	EXPECT_EQ(opPoppedTask4.value().getPriority(), 0);
	EXPECT_EQ(queue.size(0), 7);
	EXPECT_EQ(queue.size(1), 1);	// task with priority 2 should migrate to priority 1
	EXPECT_EQ(queue.size(2), 0);

	// now pop everything we have in a queue and check the last tasks IDs 
	std::vector<TaskID> tasksId;
	while (queue.size(0) != 0)
	{
		tasksId.push_back(queue.pop().value().getTaskId());
	}
	EXPECT_TRUE(queue.empty());

	EXPECT_EQ(tasksId[tasksId.size() - 2], taskPrio1Id);	// we expect a task with initial priority 1 will be the last in this queue
	EXPECT_EQ(tasksId[tasksId.size() - 1], taskPrio2Id);	// and the final one
}