#pragma once

#include <optional>
#include "Task.h"
#include "common/FIFOPolicy.h"

namespace tpool
{
	class BaseFIFOBuffer
	{
	public:
		BaseFIFOBuffer() = default;
		~BaseFIFOBuffer() {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool empty() = 0;
		virtual bool erase(TaskID id) = 0;

	protected:

	};

}
