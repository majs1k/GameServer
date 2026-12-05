#pragma once
#include <list>
#include <unordered_map>

#include "Network/NetServer.h"
#include "Utils/Packet.h"
#include "Utils/MemoryPool.h"

#include "CommonProtocol.h"
#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"


class ChatServer : public NetServer, public RpcStub
{
private:

	struct Player
	{
		uint64_t sessionId_;
		int64_t playerId_;
		Email email_;
		Nickname nickname_;
		bool isDisconnected_;
		bool isInitSector_;
		// 0 ~ 49
		unsigned short sectorX_;
		unsigned short sectorY_;

		void Initialize(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname);
	};

public:

	ChatServer();
	~ChatServer();

private:

	bool OnConnectionRequest(const std::string& ip, int port) override;
	void OnAccept(uint64_t sessionId) override;
	void OnRelease(uint64_t sessionId) override;
	void OnRecv(uint64_t sessionId, Packet* packet) override;
	void Monitoring() override;

	// ===================================================================================== //
	// Player
	// ===================================================================================== //
private:

	MemoryPool<Player> playerPool_;
	std::unordered_map<uint64_t, Player*> sessionIdToPlayer_;
	std::unordered_map<int64_t, Player*> playerMap_;

	constexpr static int SECTOR_WIDTH = 50;
	constexpr static int SECTOR_HEIGHT = 50;
	constexpr static int dx[3] = { 0, 1, -1 };
	constexpr static int dy[3] = { 0, 1, -1 };

	std::list<Player*> sector_[SECTOR_HEIGHT][SECTOR_WIDTH];

	// ===================================================================================== //
	// Protocol
	// ===================================================================================== //
private:

	enum PROTOCOL
	{
		NETWORK_PACKET = 0,
		IN_REMOVE_PLAYER = 2,
	};

	void RemovePlayer(uint64_t sessionId);
	bool IN_RemovePlayer(uint64_t sessionId);

	std::atomic<int> tps_contents_ = 0;
	std::atomic<int> tps_IN_RemovePlayer_ = 0;
	std::atomic<int> count_dupLogin_ = 0;

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	bool CS_ReqEnterServer(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey) override;
	bool CS_ReqSectorMove(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY) override;
	bool CS_ReqChat(uint64_t sessionId, int64_t playerId, Chat& chat) override;
	bool CS_ReqHeartbeat(uint64_t sessionId) override;

	// ===================================================================================== //
	// Message
	// ===================================================================================== //
protected:

	struct Message
	{
		uint64_t sessionId_;
		Packet* packet_;
		unsigned short protocol_;
		unsigned short type_;

		void Initialize(uint64_t sessionId, Packet* packet, unsigned short protocol, unsigned short type = 0)
		{
			sessionId_ = sessionId;
			packet_ = packet;
			protocol_ = protocol;
			type_ = type;
		}
	};

	static void ContentsThread(ChatServer* server);
	void ProcessMessageQueue();
	void ProcessPacket(uint64_t sessionId, Packet* packet, unsigned short protocol, unsigned short type = 0);

	std::thread contentsThread_;
	MemoryPoolTls<Message> messagePool_;
	LockFreeQueue<Message*> messageQueue_;
};
