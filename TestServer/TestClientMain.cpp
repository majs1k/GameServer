#include <conio.h>
#include "TestClient.h"
#include "Utils/ConfigLoader.h"
#include "Utils/CrashDump.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"

#define CONFIG_FILENAME			L"testclientconfig.json"

int main()
{
	CrashDump().Initialize();
	LOG_INIT("./Log", ELOG_MODE::NONE_MODE);
	ConfigLoader::Instance().Load(CONFIG_FILENAME);

	TestClient client;
	client.Connect();

	while (1)
	{
		Sleep(1000);

		client.SendTestNum();
	}

	return 0;
}
