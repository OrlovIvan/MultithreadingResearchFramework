#include "tp/Worker.h"
#include "tp/ThreadPool.h"

using namespace tpool;

namespace tpool
{
	Worker::Worker(funcPtr funcPtr, ThreadPool* tpool, std::stop_token token) :
		m_thread(funcPtr, tpool, token)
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

