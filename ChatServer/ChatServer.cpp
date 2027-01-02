#include "ChatServer.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


void ChatServer::Player::Initialize(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname)
{
	sessionId_ = sessionId;
	playerId_ = playerId;
	email_ = email;
	nickname_ = nickname;
	isDisconnected_ = false;
	isInitSector_ = false;
}

ChatServer::ChatServer()
{
	proxy_.owner_ = this;
	rpcDispatcher_.stub_ = this;

	contentsThread_ = std::thread(ContentsThread, this);

	/// 모니터링 필요 없을 시 아래 주석 처리
	//monitorClient_.Connect("127.0.0.1", 10002);
	//isConnectedMonitor_ = true;
}

ChatServer::~ChatServer()
{
	contentsThread_.join();
}

bool ChatServer::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void ChatServer::OnAccept(uint64_t sessionId)
{
}

void ChatServer::OnRelease(uint64_t sessionId)
{
	//RemovePlayer(sessionId);


	/// HACK: 로그인 연동 버전
	std::lock_guard<std::recursive_mutex> lock(contentsLock_);

	tps_IN_REMOVE_PLAYER_++;

	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
	{
		LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "release before login / id=0x%016llx", sessionId);

		return;
	}

	Player* player = it->second;

	sessionIdToPlayer_.erase(sessionId);

	if (!player->isDisconnected_)
	{
		playerMap_.erase({ player->playerId_ });

		if (player->isInitSector_)
		{
			sector_[player->sectorY_][player->sectorX_].remove(player);
		}
	}

	/// 접속 세션 정리
	//redis_.Del("session:" + std::to_string(playerId));

	// + 다른 플레이어들에게 퇴장 알림

	playerPool_.Free(player);
}

void ChatServer::OnRecv(uint64_t sessionId, Packet* packet)
{
	//unsigned short type;
	//*packet >> type;
	//
	//Message* message = messagePool_.Alloc();
	//message->Initialize(sessionId, packet, NETWORK_PACKET, type);
	//packet->AddRef();
	//
	//messageQueue_.Enqueue(message);


	/// HACK: 로그인 연동 버전
	unsigned short type;
	*packet >> type;

	bool success;
	tps_update_++;

	success = rpcDispatcher_.DispatchPacket(sessionId, packet, type);

	if (!success)
	{
		Disconnect(sessionId);
	}

	packet->Free();
}

void ChatServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);
	int tps_update = tps_update_.exchange(0);

	int tps_CS_CHAT_REQ_LOGIN = tps_CS_CHAT_REQ_LOGIN_.exchange(0);
	int tps_CS_CHAT_REQ_SECTOR_MOVE = tps_CS_CHAT_REQ_SECTOR_MOVE_.exchange(0);
	int tps_CS_CHAT_REQ_CHAT = tps_CS_CHAT_REQ_CHAT_.exchange(0);
	int tps_IN_REMOVE_PLAYER = tps_IN_REMOVE_PLAYER_.exchange(0);

	printf("---------------------------\n");
	printf("         CHAT SERVER\n");
	printf("---------------------------\n");

	printf("%14s : %10d\n", "Session", sessionCount_.load());
	printf("%14s : %10d\n", "Player", static_cast<int>(playerMap_.size()));
	printf("%14s : %10d\n", "Accept", count_accept_.load());
	printf("%14s : %10d\n", "Discon", count_disconnect_.load());
	printf("%14s : %10d\n", "DupLogin", count_dupLogin_.load());
	printf("%14s : %10d\n", "Timeout", count_recv_timeout_.load());
	printf("%14s : %10d / %2d\n", "Worker", count_worker_.load(), workerMax_);
	printf("%14s : %10d\n\n", "MessageQ", messageQueue_.Size());

	printf("%14s : %10d\n", "Accept TPS", tps_accept);
	printf("%14s : %10d\n", "RecvM TPS", tps_recv);
	printf("%14s : %10d\n", "SendM TPS", tps_send);
	printf("%14s : %10d\n", "UpdateM TPS", tps_update);
	printf("%14s : %10d\n", "Login", tps_CS_CHAT_REQ_LOGIN);
	printf("%14s : %10d\n", "Move", tps_CS_CHAT_REQ_SECTOR_MOVE);
	printf("%14s : %10d\n", "Chat", tps_CS_CHAT_REQ_CHAT);
	printf("%14s : %10d\n\n", "Remove", tps_IN_REMOVE_PLAYER);

	printf("%14s : %10d\n", "Packet Pool", packetPool_.Capacity());
	printf("%14s : %10d\n", "Message Pool", messagePool_.Capacity());
	printf("%14s : %10d\n\n", "Player Pool", playerPool_.Capacity());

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

		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_SERVER_RUN, 1, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU, static_cast<int>(cpuUsage.ProcessTotal()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM, static_cast<int>(monitor.PrivateMemoryMB()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_SESSION, sessionCount_.load(), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_PLAYER, static_cast<int>(playerMap_.size()), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS, tps_update, t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL, packetPool_.Capacity(), t);
		monitorClient_.SS_MONITOR_REQ_UPDATE(0, dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, messagePool_.Capacity(), t);
	}
}

void ChatServer::ContentsThread(ChatServer* server)
{
	while (!server->shutdown_)
	{
		server->ProcessMessageQueue();
	}
}

void ChatServer::ProcessMessageQueue()
{
	while (1)
	{
		Message* message;
		bool ret = messageQueue_.Dequeue(message);

		if (ret == false)
			break;

		uint64_t sessionId = message->sessionId_;
		Packet* packet = message->packet_;
		unsigned short protocol = message->protocol_;
		unsigned short type = message->type_;

		tps_update_++;

		ProcessPacket(sessionId, packet, protocol, type);

		if (packet != nullptr)
		{
			packet->Free();
		}

		messagePool_.Free(message);
	}
}

void ChatServer::ProcessPacket(uint64_t sessionId, Packet* packet, unsigned short protocol, unsigned short type)
{
	bool success = true;

	switch (protocol)
	{
	case NETWORK_PACKET:

		success = rpcDispatcher_.DispatchPacket(sessionId, packet, type);
		break;

	case REMOVE_PLAYER:

		tps_IN_REMOVE_PLAYER_++;
		success = HANDLER_IN_REQ_REMOVE_PLAYER(sessionId);
		break;

	default:

		__debugbreak();
	}

	if (!success)
	{
		Disconnect(sessionId);

		LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "ProcessPacket Disconnect() / id=0x%016llx / protocol=%d / type=%d", sessionId, protocol, type);
	}
}

//void ChatServer_Multi::CreatePkt_SS_ReqSectorMove(Message* message, uint64_t sessionId, int64_t playerId, unsigned short sectorX, unsigned short sectorY)
//{
//	Packet* packet = packetPool_.Alloc();
//	packet->Initialize();
//
//	Pkt_SectorMove* buffer = reinterpret_cast<Pkt_SectorMove*>(packet->GetBodyPtr());
//
//	buffer->playerId_ = playerId;
//	buffer->sectorX_ = sectorX;
//	buffer->sectorY_ = sectorY;
//
//	message->Initialize(sessionId, packet, IN_SECTOR_MOVE);
//}
//
//bool ChatServer_Multi::IN_ReqSectorMove(uint64_t sessionId, Packet* packet)
//{
//	Pkt_SectorMove* pkt = reinterpret_cast<Pkt_SectorMove*>(packet->GetBodyPtr());
//
//	int64_t playerId = pkt->playerId_;
//	ushort sectorX = pkt->sectorX_;
//	ushort sectorY = pkt->sectorY_;
//	Player* player;
//}
