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
	Task task(funcObj, 0, description);
	EXPECT_EQ(task.getState(), TaskState::Created);
	EXPECT_EQ(task.getDescription(), description);
}

TEST(TestTask, TestTaskState)
{
	auto funcObj = [&]() {return;};
	Task task(funcObj);
	EXPECT_EQ(task.getState(), TaskState::Created);
}

TEST(TestTask, TestTaskPriority)
{
	auto funcObj = [&]() {return;};
	Task task1(funcObj);
	EXPECT_EQ(task1.getPriority(), 0);

	Task task2(funcObj, 1);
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
	Task task(funcObj);
	
	task.run();				// eplicit task running
	EXPECT_EQ(testVal, 1);

	task();					// task running by using operator()
	EXPECT_EQ(testVal, 2);
}

TEST(TestTask, TestTaskId)
{
	auto funcObj = [&]() {return;};
	Task task(funcObj);
	EXPECT_NE(task.getTaskId(), 0);
}
