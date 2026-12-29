#include "pch.h"
#include "tp/Task.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace common;

TEST(TestTask, GlobalSettingsInit)
{
#ifdef _DEBUG
	//GlobalSettings::instance();
#endif
}

TEST(TestTask, TestTaskDescription)
{
	auto funcObj = [&]() {return;};
	std::string description{ "Test task" };
	Task task(0, funcObj);
	task.setDescription(description);
	EXPECT_EQ(task.getState(), TaskState::Created);
	EXPECT_EQ(task.getDescription(), description);
}

TEST(TestTask, TestTaskState)
{
	auto funcObj = [&]() {return;};
	Task task(0, funcObj);
	EXPECT_EQ(task.getState(), TaskState::Created);
}

TEST(TestTask, TestTaskPriority)
{
	auto funcObj = [&]() {return;};
	Task task1(0, funcObj);
	EXPECT_EQ(task1.getPriority(), 0);

	Task task2(1, funcObj);
	EXPECT_EQ(task2.getPriority(), 1);

	EXPECT_TRUE(task1 < task2);
}

TEST(TestTask, TestFunctionWork)
{
	int testVal{0};
	auto funcObj = [&]()
		{
			testVal++;
			return;
		};
	Task task(0, funcObj);
	
	task.run();				// eplicit task running
	EXPECT_EQ(testVal, 1);

	task();					// task running by using operator()
	EXPECT_EQ(testVal, 2);
}

TEST(TestTask, TestTaskId)
{
	auto funcObj = [&]() {return;};
	Task task(0, funcObj);
	EXPECT_NE(task.getTaskId(), 0);
}

void testFunc(int* val)
{
	(*val)++;
	return;
}

TEST(TestTask, TestTaskArgs)
{
	auto funcObjArgs = [](int* val) {
		(*val)++;
		return;
		};
	int value = 0;
	Task task1(0, funcObjArgs, &value);
	EXPECT_NE(task1.getTaskId(), 0);
	task1.run();
	std::this_thread::sleep_for(Milliseconds(10));
	EXPECT_EQ(value, 1);

	Task task2(0, testFunc, &value);
	EXPECT_NE(task2.getTaskId(), 0);
	task2.run();
	std::this_thread::sleep_for(Milliseconds(10));
	EXPECT_EQ(value, 2);
}

double testDoubleFunc(double a, double b)
{
	return a + b;
}

TEST(TestTask, TestTaskResult)
{
	const std::string desc{ "Task with result" };
	auto [taskWithResult, resultFuture] = tpool::makeTaskWithResult(0, testDoubleFunc, 1.0, 2.0);
	taskWithResult.setDescription(desc);
	
	EXPECT_EQ(taskWithResult.getDescription(), desc);
	taskWithResult.run();
	std::this_thread::sleep_for(Milliseconds(10));

	EXPECT_DOUBLE_EQ(resultFuture.get(), 3.0);
	EXPECT_DOUBLE_EQ(taskWithResult.getResultFuture<double>().get(), 3.0);
}
