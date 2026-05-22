#include "pch.h"
#include "tp/Task.h"

TEST(TestTask, TestTaskState)
{
	auto funcObj = [&]() {return;};
	tpool::Task task(funcObj);
	EXPECT_EQ(task.getState(), tpool::TaskState::Created);
}

TEST(TestTask, TestTaskPriority)
{
	auto funcObj = [&]() {return;};
	tpool::Task task1(funcObj);
	EXPECT_EQ(task1.getPriority(), 0);

	tpool::Task task2(funcObj, 1);
	EXPECT_EQ(task2.getPriority(), 1);
}