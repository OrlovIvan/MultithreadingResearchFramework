#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Task.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace common;

TEST(TestSimpleQueue, DISABLED_TestTaskDescription)
{
	QueueSettings queueSettings{ .queueType = TaskQueueType::SimplePriorityQueue };
	BaseTaskQueuePtr queue;
	createQueue(queue, queueSettings);
	EXPECT_EQ(queue->getQueueType(), TaskQueueType::SimplePriorityQueue);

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
