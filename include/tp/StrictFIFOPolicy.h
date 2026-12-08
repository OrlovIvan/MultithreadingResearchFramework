#pragma once

#include "BaseFIFOPolicy.h"
#include <optional>
#include <mutex>

namespace tpool
{
	/*class StrictFIFOBuffer : public BaseFIFOBuffer
	{
	public:
		StrictFIFOBuffer() = default;
		~StrictFIFOBuffer() {};

		virtual bool push(Task&&) = 0;
		virtual std::optional<Task> pop() = 0;
		virtual size_t size() const = 0;
		virtual bool empty() = 0;
		virtual bool erase(TaskID id) = 0;

	protected:

	};*/
}
