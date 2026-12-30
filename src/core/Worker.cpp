#include "tp/Worker.h"
#include "tp/ThreadPool.h"

using namespace tpool;

namespace tpool
{
	Worker::Worker(TheadLoopFunctionPtr funcPtr, ThreadPool* tpool, std::stop_token token, unsigned int index) :
		m_index(index),
		m_thread(funcPtr, tpool, token, m_index)
	{
	}

	Worker::~Worker()
	{
		shutdown();
	}

	void Worker::shutdown()
	{
		if (m_thread.joinable())
			m_thread.join();
	}
}

