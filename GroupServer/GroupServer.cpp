#include "GroupServer.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


GroupServer::GroupServer()
{
	rpc_.owner_ = this;
	rpcDispatcher_.stub_ = this;

	authGroup_ = new AuthGroup(this);
	gameGroup_ = new GameGroup(this);

	/// 모니터링 필요 없을 시 아래 주석 처리
	//monitorClient_.Connect("127.0.0.1", 10002);
	//isConnectedMonitor_ = true;
}

GroupServer::~GroupServer()
{
}

bool GroupServer::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void GroupServer::OnAccept(uint64_t sessionId)
{
}

void GroupServer::OnRelease(uint64_t sessionId)
{
}

void GroupServer::OnRecv(uint64_t sessionId, Packet* packet)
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

void GroupServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);
	int tps_update = tps_update_.exchange(0);

	int tps_CS_CHAT_REQ_LOGIN = tps_CS_CHAT_REQ_LOGIN_.exchange(0);

	printf("-------------------------\n");
	printf("        CHAT SERVER\n");
	printf("-------------------------\n");

	printf("%14s : %8d\n", "Session", sessionCount_.load());
	printf("%14s : %8d\n", "Accept", count_accept_.load());
	printf("%14s : %8d\n", "Discon", count_disconnect_.load());
	printf("%14s : %8d\n", "DupLogin", count_dupLogin_.load());
	printf("%14s : %8d\n", "Timeout", count_recv_timeout_.load());
	printf("%14s : %8d / %2d\n", "Worker", count_worker_.load(), workerMax_);

	printf("%14s : %8d\n", "Accept TPS", tps_accept);
	printf("%14s : %8d\n", "RecvM TPS", tps_recv);
	printf("%14s : %8d\n", "SendM TPS", tps_send);
	printf("%14s : %8d\n", "UpdateM TPS", tps_update);
	printf("%14s : %8d\n", "Login", tps_CS_CHAT_REQ_LOGIN);

	printf("%14s : %8d\n", "Packet Pool", packetPool_.Capacity());

	cpuUsage.UpdateCpuTime();
	monitor.Update();

	printf("%14s : %8.2f %% / U %5.2f %% / K %5.2f %%\n",
		"Process CPU", cpuUsage.ProcessTotal(),
		cpuUsage.ProcessUser(), cpuUsage.ProcessKernel());

	printf("%14s : %8.2f MB\n",
		"Private Mem", monitor.PrivateMemoryMB());

	printf("%14s : %8.2f KB/s\n", "Network Recv", monitor.NetworkRecvKB());
	printf("%14s : %8.2f KB/s\n\n", "Network Send", monitor.NetworkSendKB());

	if (isConnectedMonitor_)
	{
		int t = static_cast<int>(time(nullptr));

		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_SERVER_RUN, 1, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_SERVER_CPU, static_cast<int>(cpuUsage.ProcessTotal()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_SERVER_MEM, static_cast<int>(monitor.PrivateMemoryMB()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_SESSION, sessionCount_.load(), t);

		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_AUTH_PLAYER, authGroup_->count_player_, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_GAME_PLAYER, gameGroup_->count_player_, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_ACCEPT_TPS, tps_accept, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS, tps_recv, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS, tps_send, t);

		// TODO: DB 저장 메시지 처리 TPS
		// monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_DB_WRITE_TPS, tps_db_write, t);
		// TODO: DB 저장 메시지 큐 개수
		// monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_DB_WRITE_MSG, dbWriteQueueSize, t);

		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS, authGroup_->Fps(), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS, gameGroup_->Fps(), t);

		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_GAME_PACKET_POOL, packetPool_.Capacity(), t);
	}
}
