#include <conio.h>
#include "TestClient.h"
#include "Utils/ConfigLoader.h"
#include "Utils/CrashDump.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


int main()
{
	CrashDump().Initialize();
	LOG_INIT("./Log", ELOG_MODE::NONE_MODE);

	TestClient client;
	client.Connect("127.0.0.1", 6000);

	while (1)
	{
		Sleep(1000);

		client.SendTestNum();
	}

	return 0;
}
