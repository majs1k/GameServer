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
	isDisconnected_ = false;
	isInitSector_ = false;
}

ChatServer::ChatServer()
{
	g_Proxy.owner_ = this;
	g_Dispatcher.stub_ = this;

	contentsThread_ = std::thread(ContentsThread, this);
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
	RemovePlayer(sessionId);
}

void ChatServer::OnRecv(uint64_t sessionId, Packet* packet)
{
	unsigned short type;
	*packet >> type;

	Message* message = messagePool_.Alloc();
	message->Initialize(sessionId, packet, NETWORK_PACKET, type);
	packet->AddRef();

	messageQueue_.Enqueue(message);
}

void ChatServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_contents = tps_contents_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);

	int tps_SS_RemovePlayer = tps_IN_RemovePlayer_.exchange(0);
	int tps_CS_ReqEnterServer = tps_CS_ReqEnterServer_.exchange(0);
	int tps_CS_ReqSectorMove = tps_CS_ReqSectorMove_.exchange(0);
	int tps_CS_ReqChat = tps_CS_ReqChat_.exchange(0);

	printf("-------------------------\n");
	printf("        CHAT SERVER\n");
	printf("-------------------------\n");

	printf("%14s : %8d\n", "Session", sessionCount_.load());
	//printf("%14s : %8d\n\n", "Player", playerCount_);
	printf("%14s : %8d\n\n", "Player", static_cast<int>(playerMap_.size()));

	printf("%14s : %8d\n", "Accept", count_accept_.load());
	printf("%14s : %8d\n", "Discon", count_disconnect_.load());
	printf("%14s : %8d\n", "DupLogin", count_dupLogin_.load());
	printf("%14s : %8d\n", "AcptTimeout", count_accept_timeout_.load());
	printf("%14s : %8d\n", "IdleTimeout", count_recv_timeout_.load());
	printf("%14s : %8d\n", "TimeRecvMax", static_cast<int>(timeRecvMax_));

	//printf("%14s : %8d\n", "MessageQ", messageQueue_.Size());
	printf("%14s : %8d / %2d\n\n", "Worker", count_worker_.load(), workerMax_);

	printf("%14s : %8d\n", "Accept TPS", tps_accept);
	printf("%14s : %8d\n", "Contents TPS", tps_contents);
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
		ushort protocol = message->protocol_;
		ushort type = message->type_;

		tps_contents_++;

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
	bool success;

	switch (protocol)
	{
	case NETWORK_PACKET:

		success = g_Dispatcher.DispatchPacket(sessionId, packet, type);
		break;

	case IN_REMOVE_PLAYER:

		tps_IN_RemovePlayer_++;
		success = IN_RemovePlayer(sessionId);
		break;

	default:

		__debugbreak();
	}

	if (!success)
	{
		Disconnect(sessionId);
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
//
//}
