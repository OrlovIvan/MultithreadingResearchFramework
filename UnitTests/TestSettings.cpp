#include "pch.h"
#include "tp/ThreadPool.h"
#include "tp/Settings.h"

using namespace tpool;
using namespace common;

TEST(TestSettings, DISABLED_TestSettingsRead)
{
	auto settingsOp = readSettingsFromFile("TestConfig.json");
	EXPECT_TRUE(settingsOp.has_value());
	if (settingsOp.has_value())
	{
		ThreadPoolSettings& settings = settingsOp.value();
		EXPECT_EQ(settings.affinity, ThreadsAffinity::NoAffinity);
		EXPECT_EQ(settings.threadCount, 8);
		EXPECT_EQ(settings.profilerState, profiler::ProfilerState::Deactivated);
		EXPECT_EQ(settings.startCondition, ThreadPoolCreationState::Running);
		//EXPECT_EQ(settings.queueSettings.priorityOneMaxQueueTimeMs, Milliseconds(50));
		//EXPECT_EQ(settings.queueSettings.customPolynomeCoefs.size(), 3);
		//EXPECT_DOUBLE_EQ(settings.queueSettings.customPolynomeCoefs.at(2), 3.3);
	}	 
}
