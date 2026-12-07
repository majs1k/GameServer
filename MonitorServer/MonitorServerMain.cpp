#include <conio.h>
#include "MonitorServer.h"
#include "Utils/Config.h"
#include "Utils/CrashDump.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"

#define CONFIG_FILENAME			L"monitorconfig.json"


int main()
{
	CrashDump().Initialize();
	g_Config.Load(CONFIG_FILENAME);
	LOG_INIT("./Log", ELOG_MODE::ERROR_MODE);

	MonitorLanServer server1;
	server1.Start(g_Config.GetString("IP"), 10002, g_Config.GetInt("SESSION_MAX"), g_Config.GetInt("CONCURRENT_MAX"), g_Config.GetInt("WORKER_MAX"));

	MonitorNetServer server2;
	server2.Start(g_Config.GetString("IP"), g_Config.GetInt("PORT"), g_Config.GetInt("SESSION_MAX"), g_Config.GetInt("CONCURRENT_MAX"), g_Config.GetInt("WORKER_MAX"));

	server1.SetNetServer(&server2);

	while (1)
	{
		if (GetAsyncKeyState(VK_ESCAPE) & 0x0001)
		{
			__debugbreak();
			break;
		}

		//else if (GetAsyncKeyState('X') & 0x0001)
		//	break;

		Sleep(1000);
	}

	//server1.Stop();
	server2.Stop();
	return 0;
}
