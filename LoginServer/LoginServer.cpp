#include "LoginServer.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


LoginServer::LoginServer()
{
	proxy_.owner_ = this;
	rpcDispatcher_.stub_ = this;

	CreateTable();

	/// 모니터링 필요 없을 시 아래 주석 처리
	monitorClient_.Connect("127.0.0.1", 10002);
	isConnectedMonitor_ = true;
}

LoginServer::~LoginServer()
{
}

bool LoginServer::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void LoginServer::OnAccept(uint64_t sessionId)
{
}

void LoginServer::OnRelease(uint64_t sessionId)
{
}

void LoginServer::OnRecv(uint64_t sessionId, Packet* packet)
{
	unsigned short type;
	*packet >> type;

	bool success;
	tps_update_++;

	success = rpcDispatcher_.DispatchPacket(sessionId, packet, type);

	if (!success)
	{
		Disconnect(sessionId);
	}
}

void LoginServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_update = tps_update_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);
	double loginAvg = 0;

	loginMutex_.lock();

	if(loginCount_ != 0)
		loginAvg = loginTotal_ / loginCount_;

	loginMutex_.unlock();

	counter_++;

	if (counter_ % 60 == 0)
	{
		LOG("LOGINSERVER", ELOG::SYSTEM_LEVEL, "avg:%f / min:%f / max:%f", loginAvg, loginMin_, loginMax_);

		loginMutex_.lock();

		loginTotal_ = 0.0;
		loginCount_ = 0;
		loginMin_ = 1'000'000.0;
		loginMax_ = 0.0;

		loginMutex_.unlock();
	}

	printf("---------------------------\n");
	printf("         Login SERVER\n");
	printf("---------------------------\n");

	printf("%14s : %10d\n\n", "Session", sessionCount_.load());

	printf("%14s : %10d\n", "Accept", count_accept_.load());
	printf("%14s : %10d\n", "Discon", count_disconnect_.load());
	printf("%14s : %10d\n", "Timeout", count_recv_timeout_.load());
	printf("%14s : %10d / %2d\n\n", "Worker", count_worker_.load(), workerMax_);

	printf("%14s : %10d\n", "Accept TPS", tps_accept);
	printf("%14s : %10d\n", "Update TPS", tps_update);
	printf("%14s : %10d\n", "Wait Thread", count_loginWait_.load());
	printf("%14s : %10.2f\n", "Login Avg(ms)", loginAvg);
	printf("%14s : %10.2f\n", "Login Min(ms)", loginMin_);
	printf("%14s : %10.2f\n\n", "Login Max(ms)", loginMax_);

	printf("%14s : %10d\n", "RecvM TPS", tps_recv);
	printf("%14s : %10d\n\n", "SendM TPS", tps_send);

	printf("%14s : %10d\n\n", "Packet Pool", packetPool_.Capacity());

	cpuUsage.UpdateCpuTime();
	monitor.Update();

	printf("%14s : %10.2f %% / U %10.2f %% / K %10.2f %%\n",
		"Process CPU", cpuUsage.ProcessTotal(),
		cpuUsage.ProcessUser(), cpuUsage.ProcessKernel());

	printf("%14s : %10.2f MB\n",
		"Private Mem", monitor.PrivateMemoryMB());

	printf("%14s : %10.2f KB/s\n", "Network Recv", monitor.NetworkRecvKB());
	printf("%14s : %10.2f KB/s\n\n", "Network Send", monitor.NetworkSendKB());

	if (isConnectedMonitor_)
	{
		int t = static_cast<int>(time(nullptr));

		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_RUN, 1, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU, static_cast<int>(cpuUsage.ProcessTotal()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM, static_cast<int>(monitor.PrivateMemoryMB()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_LOGIN_SESSION, sessionCount_.load(), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS, tps_update, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL, packetPool_.Capacity(), t);
	}
}

void LoginServer::CreateTable()
{
	//mysql_.Execute(
	//	"DROP TABLE users;"
	//);

	mysql_.Execute(
		"CREATE TABLE IF NOT EXISTS users ("
		"user_id BIGINT PRIMARY KEY,"
		"email VARCHAR(100) NOT NULL UNIQUE,"
		"nickname VARCHAR(100) NOT NULL UNIQUE,"
		"created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
		"updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP "
		"ON UPDATE CURRENT_TIMESTAMP,"
		"last_login_at TIMESTAMP"
		")"
	);
}
