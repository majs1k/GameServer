#include <conio.h>
#include "ChatServer_Multi.h"
#include "Utils/Config.h"
#include "Utils/CrashDump.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"

#define CONFIG_FILENAME			L"chatconfig.json"


int main()
{
	CrashDump().Initialize();
	g_Config.Load(CONFIG_FILENAME);
	LOG_INIT("./Log", ELOG_MODE::ERROR_MODE);

	ChatServer_Multi server;
	server.Start(g_Config.GetString("IP"), g_Config.GetInt("PORT"), g_Config.GetInt("SESSION_MAX"), g_Config.GetInt("CONCURRENT_MAX"), g_Config.GetInt("WORKER_MAX"));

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

	server.Stop();
	return 0;
}
