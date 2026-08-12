#pragma once

#include <atomic>

namespace tpool
{
	class GlobalSettings
	{
	public:
		static GlobalSettings* instance()
		{
			if (ptr == nullptr)
			{
				ptr = new GlobalSettings();
			}
			return ptr;
		}

	private:
		GlobalSettings() = default;

		static GlobalSettings* ptr;
	};

} //namespace tpool
