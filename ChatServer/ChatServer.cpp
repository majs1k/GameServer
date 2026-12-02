#include "ChatServer.h"
#include "RpcModule.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


void ChatServer::Player::Initialize(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname)
{
	sessionId_ = sessionId;
	playerId_ = playerId;
	email_ = email;
	nickname_ = nickname;
	isLogin_ = true;
	isInitSector_ = false;
}

//void ChatServer::Player::Initialize(uint64_t sessionId)
//{
//	sessionId_ = sessionId;
//	isLogin_ = false;
//	isInitSector_ = false;
//}

ChatServer::ChatServer()
{
	proxy_.owner_ = this;
	dispatcher_.stub_ = this;
}

ChatServer::~ChatServer()
{
}

bool ChatServer::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void ChatServer::OnAccept(uint64_t sessionId)
{
	//CreatePlayer(sessionId);
}

void ChatServer::OnRelease(uint64_t sessionId)
{
	RemovePlayer(sessionId);
}

void ChatServer::OnRecv(uint64_t sessionId, Packet* packet)
{
}

void ChatServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_contents = tps_contents_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);

	int tps_SS_CreatePlayer = tps_IN_CreatePlayer_.exchange(0);
	int tps_SS_RemovePlayer = tps_IN_RemovePlayer_.exchange(0);
	int tps_CS_ReqEnterServer = tps_CS_ReqEnterServer_.exchange(0);
	int tps_CS_ReqSectorMove = tps_CS_ReqSectorMove_.exchange(0);
	int tps_CS_ReqChat = tps_CS_ReqChat_.exchange(0);

	printf("-------------------------\n");
	printf("        CHAT SERVER\n");
	printf("-------------------------\n");

	printf("%14s : %8d\n", "Session", sessionCount_.load());
	printf("%14s : %8d\n\n", "Player", playerCount_);

	printf("%14s : %8d\n", "Accept", count_accept_.load());
	printf("%14s : %8d\n", "Discon", count_disconnect_.load());
	printf("%14s : %8d\n", "DupLogin", count_dupLogin_.load());
	printf("%14s : %8d\n", "Timeout", count_timeout_.load());
	//printf("%14s : %8d\n", "MessageQ", messageQueue_.Size());
	printf("%14s : %8d / %2d\n\n", "Worker", count_worker_.load(), workerMax_);
		
	printf("%14s : %8d\n", "Accept TPS", tps_accept);
	printf("%14s : %8d\n", "Contents TPS", tps_contents);
	printf("%14s : %8d\n", "Create", tps_SS_CreatePlayer);
	printf("%14s : %8d\n", "Remove", tps_SS_RemovePlayer);
	printf("%14s : %8d\n", "Recv TPS", tps_recv);
	printf("%14s : %8d\n", "Enter", tps_CS_ReqEnterServer);
	printf("%14s : %8d\n", "Move", tps_CS_ReqSectorMove);
	printf("%14s : %8d\n", "Chat", tps_CS_ReqChat);
	printf("%14s : %8d\n\n", "Send TPS", tps_send);

	printf("%14s : %8d\n", "Packet Pool", packetPool_.Capacity());
	//printf("%14s : %8d\n", "Message Pool", messagePool_.Capacity());
	printf("%14s : %8d\n\n", "Player Pool", playerPool_.Capacity());
}
