#include "pch.h"
#include "tp/Task.h"

TEST(TestTask, TestTaskState)
{
	auto funcObj = [&]() {return;};
	tpool::Task task(funcObj);
}