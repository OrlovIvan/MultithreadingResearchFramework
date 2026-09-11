#include "common/Common.h"
#include <windows.h>

namespace common
{
	std::string getCPUAndMemoryInfo()
	{
		try
		{
			int CPUInfo[4] = { -1 };
			unsigned   nExIds, i = 0;
			char CPUBrandString[0x40];
			// Get the information associated with each extended ID.
			__cpuid(CPUInfo, 0x80000000);
			nExIds = CPUInfo[0];
			for (i = 0x80000000; i <= nExIds; ++i)
			{
				__cpuid(CPUInfo, i);
				// Interpret CPU brand string
				if (i == 0x80000002)
					memcpy(CPUBrandString, CPUInfo, sizeof(CPUInfo));
				else if (i == 0x80000003)
					memcpy(CPUBrandString + 16, CPUInfo, sizeof(CPUInfo));
				else if (i == 0x80000004)
					memcpy(CPUBrandString + 32, CPUInfo, sizeof(CPUInfo));
			}
			//string includes manufacturer, model and clockspeed

			std::ostringstream os;
			os << std::endl;
			os << "-----------------------" << std::endl;
			os << "CPU Type: " << CPUBrandString << std::endl;
			SYSTEM_INFO sysInfo;
			GetSystemInfo(&sysInfo);
			os << "Number of Cores: " << sysInfo.dwNumberOfProcessors << std::endl;

			MEMORYSTATUSEX statex;
			statex.dwLength = sizeof(statex);
			GlobalMemoryStatusEx(&statex);
			os << "Total System Memory: " << (statex.ullTotalPhys / 1024) / 1024 << "MB" << std::endl;
			os << "-----------------------" << std::endl;
			return os.str();
		}
		catch (...)
		{
			return "Reading CPU and Memory error";
		}
	}
}
