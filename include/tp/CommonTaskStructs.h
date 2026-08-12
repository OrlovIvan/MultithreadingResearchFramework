#pragma once

namespace tpool
{
	enum class TaskState
	{
		None,
		Created,
		Queued,
		Running,
		Waiting,	//TODO: time points for waiting
		Finished,
		Failed,
		Cancelled
	};

} //namespace tpool