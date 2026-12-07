#include <conio.h>
#include "TestServer.h"
#include "Utils/Config.h"
#include "Utils/CrashDump.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"

#define CONFIG_FILENAME			L"testconfig.json"


int main()
{
	CrashDump().Initialize();
	g_Config.Load(CONFIG_FILENAME);
	LOG_INIT("./Log", ELOG_MODE::NONE_MODE);

	TestServer server;
	server.Start(g_Config.GetString("IP"), g_Config.GetInt("PORT"), g_Config.GetInt("SESSION_MAX"), g_Config.GetInt("CONCURRENT_MAX"), g_Config.GetInt("WORKER_MAX"));

	while (1)
	{
		if (GetAsyncKeyState(VK_ESCAPE) & 0x0001)
		{
			__debugbreak();
		}

		//if (GetAsyncKeyState('X') & 0x0001)
		//	break;
	}

	server.Stop();
	return 0;
}
