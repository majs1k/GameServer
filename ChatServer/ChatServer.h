#pragma once
#include <list>
#include <unordered_map>

#include "Network/NetServer.h"
//#include "Network_Lock/NetServer_Lock.h"
#include "Utils/MemoryPool.h"
#include "Database/MySQL.h"
#include "Database/Redis.h"

#include "CommonProtocol.h"
#include "RpcModule.h"
#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"

#include "MonitorClient.h"
#include "Utils/Monitor.h"


class ChatServer : public NetServer, public RpcStub
{
public:

	ChatServer();
	~ChatServer();

private:

	bool OnConnectionRequest(const std::string& ip, int port) override;
	void OnAccept(uint64_t sessionId) override;
	void OnRelease(uint64_t sessionId) override;
	void OnRecv(uint64_t sessionId, Packet* packet) override;

	// ===================================================================================== //
	// Monitor
	// ===================================================================================== //
private:

	void Monitoring() override;

	CpuUsage cpuUsage;
	Monitor monitor{ "ChatServer" };

	MonitorClient monitorClient_;
	bool isConnectedMonitor_ = false;

	// ===================================================================================== //
	// Player
	// ===================================================================================== //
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
	bool IN_CHAT_REMOVE_PLAYER(uint64_t sessionId);

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> tps_IN_REMOVE_PLAYER_ = 0;
	std::atomic<int> count_dupLogin_ = 0;

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	bool CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey) override;
	bool CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY) override;
	bool CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat) override;
	bool CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId) override;

	RpcProxy proxy_;

	// ===================================================================================== //
	// Message
	// ===================================================================================== //
private:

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
	//LockFreeQueue<Message*> messageQueue_;
	LockQueue<Message*> messageQueue_;
	MemoryPoolTls<Message> messagePool_;

	std::recursive_mutex contentsLock_;
	//std::recursive_mutex dbReadLock_;


	// ===================================================================================== //
	// DB
	// ===================================================================================== //
private:

	//MySQL mysql_;
	RedisTls redis_;
};
