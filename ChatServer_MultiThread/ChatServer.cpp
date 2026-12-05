#include "ChatServer_Multi.h"
#include "RpcModule.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


ChatServer_Multi::ChatServer_Multi()
{
	g_Proxy.owner_ = this;
	//g_Dispatcher.stub_ = this;

	mapGroup0_ = new MapGroup(this);
	mapGroup1_ = new MapGroup(this);
	mapGroup2_ = new MapGroup(this);
	mapGroup3_ = new MapGroup(this);

	loginGroup_ = new LoginGroup(this);

	RegisterGroup(mapGroup0_);
	RegisterGroup(mapGroup1_);
	RegisterGroup(mapGroup2_);
	RegisterGroup(mapGroup3_);

	RegisterGroup(loginGroup_);
}

ChatServer_Multi::~ChatServer_Multi()
{
}

bool ChatServer_Multi::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void ChatServer_Multi::OnAccept(uint64_t sessionId)
{
	MoveGroup(sessionId, loginGroup_);
}

void ChatServer_Multi::OnRelease(uint64_t sessionId)
{
}

void ChatServer_Multi::OnRecv(uint64_t sessionId, Packet* packet)
{
}

void ChatServer_Multi::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	//int tps_contents = tps_contents_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);

	//int tps_SS_RemovePlayer = tps_IN_RemovePlayer_.exchange(0);
	//int tps_CS_ReqEnterServer = tps_CS_ReqEnterServer_.exchange(0);
	//int tps_CS_ReqSectorMove = tps_CS_ReqSectorMove_.exchange(0);
	//int tps_CS_ReqChat = tps_CS_ReqChat_.exchange(0);

	printf("-------------------------\n");
	printf("        CHAT SERVER\n");
	printf("-------------------------\n");

	printf("%14s : %8d\n", "Session", sessionCount_.load());
	printf("%14s : %8d\n", "Accept", count_accept_.load());
	printf("%14s : %8d\n", "Discon", count_disconnect_.load());
	printf("%14s : %8d\n", "DupLogin", loginGroup_->count_dupLogin_.load());
	printf("%14s : %8d\n", "AcptTimeout", count_accept_timeout_.load());
	printf("%14s : %8d\n", "IdleTimeout", count_recv_timeout_.load());
	printf("%14s : %8d / %2d\n\n", "Worker", count_worker_.load(), workerMax_);

	printf("%14s : %8d\n", "Accept TPS", tps_accept);
	printf("%14s : %8d\n", "Recv TPS", tps_recv);
	printf("%14s : %8d\n\n", "Send TPS", tps_send);

	printf("%14s : %8d\n", "Packet Pool", packetPool_.Capacity());
	printf("%14s : %8d\n", "Player Pool", playerPool_.Capacity());
	printf("%14s : %8d\n\n", "Player Temp ", static_cast<int>(tempSessionIdToPlayerMap_.size()));

	printf("%-10s | Player: %8d | Join: %8d | Leave: %8d | Release: %8d\n",
		"Login",
		static_cast<int>(loginGroup_->sessionIdToPlayer_.size()),
		loginGroup_->count_join_.load(),
		loginGroup_->count_leave_.load(),
		loginGroup_->count_release_.load());

	printf("%-10s | Player: %8d | Join: %8d | Leave: %8d | Release: %8d\n",
		"Map_0",
		static_cast<int>(mapGroup0_->sessionIdToPlayer_.size()),
		mapGroup0_->count_join_.load(),
		mapGroup0_->count_leave_.load(),
		mapGroup0_->count_release_.load());

	printf("%-10s | Player: %8d | Join: %8d | Leave: %8d | Release: %8d\n",
		"Map_1",
		static_cast<int>(mapGroup1_->sessionIdToPlayer_.size()),
		mapGroup1_->count_join_.load(),
		mapGroup1_->count_leave_.load(),
		mapGroup1_->count_release_.load());

	printf("%-10s | Player: %8d | Join: %8d | Leave: %8d | Release: %8d\n",
		"Map_2",
		static_cast<int>(mapGroup2_->sessionIdToPlayer_.size()),
		mapGroup2_->count_join_.load(),
		mapGroup2_->count_leave_.load(),
		mapGroup2_->count_release_.load());

	printf("%-10s | Player: %8d | Join: %8d | Leave: %8d | Release: %8d\n",
		"Map_3",
		static_cast<int>(mapGroup3_->sessionIdToPlayer_.size()),
		mapGroup3_->count_join_.load(),
		mapGroup3_->count_leave_.load(),
		mapGroup3_->count_release_.load());


	//printf("%14s : %8d\n", "Contents TPS", tps_contents);
	//printf("%14s : %8d\n", "Enter", tps_CS_ReqEnterServer);
	//printf("%14s : %8d\n", "Move", tps_CS_ReqSectorMove);
	//printf("%14s : %8d\n", "Chat", tps_CS_ReqChat);
}
