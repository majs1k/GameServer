#include "ChatServer_Multi.h"
#include "RpcModule.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


void ChatServer_Multi::Player::Initialize(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname)
{
	sessionId_ = sessionId;
	playerId_ = playerId;
	email_ = email;
	nickname_ = nickname;
	isLogin_ = true;
	isInitSector_ = false;
}

//void ChatServer_Multi::Player::Initialize(uint64_t sessionId)
//{
//	sessionId_ = sessionId;
//	isLogin_ = false;
//	isInitSector_ = false;
//}

ChatServer_Multi::ChatServer_Multi()
{
	proxy_.owner_ = this;
	dispatcher_.stub_ = this;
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
	//CreatePlayer(sessionId);
}

void ChatServer_Multi::OnRelease(uint64_t sessionId)
{
	RemovePlayer(sessionId);
}

void ChatServer_Multi::OnRecv(uint64_t sessionId, Packet* packet)
{
	//Player* player;

	//{
	//	std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

	//	auto it = sessionIdToPlayer_.find(sessionId);

	//	if (it == sessionIdToPlayer_.end())
	//		return;

	//	player = it->second;
	//}

	//unsigned short type;
	//*packet >> type;

	//Message* message = messagePool_.Alloc();
	//message->Initialize(sessionId, packet, CS_NETWORK_PACKET, type);
	//packet->AddRef();

	//messageQueue_[player->mapId_].Enqueue(message);
}

void ChatServer_Multi::Monitoring()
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

int ChatServer_Multi::SectorToMapId(unsigned short x, unsigned short y)
{
	if (0 <= x && x < 25 && 0 <= y && y < 25)
		return  0;
	else if (25 <= x && x < 50 && 0 <= y && y < 25)
		return 1;
	else if (0 <= x && x < 25 && 25 <= y && y < 50)
		return 2;
	else if (25 <= x && x < 50 && 25 <= y && y < 50)
		return 3;
	else
		return -1;
}
