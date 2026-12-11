#pragma once
#include <list>
#include <unordered_map>

#include "Network/NetServer.h"
#include "Utils/Packet.h"
#include "Utils/MemoryPoolTls.h"

#include "CommonProtocol.h"
#include "RpcModule.h"
#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"

#include "MapGroup.h"
#include "Player.h"

#include "Utils/Monitor.h"


class ChatServer_Multi : public NetServer, public RpcStub
{
	friend class MapGroup;

public:

	ChatServer_Multi();
	~ChatServer_Multi();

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
	Monitor monitor{ "ChatServer_MultiThread" };

	//MonitorClient monitorClient_;

	// ===================================================================================== //
	// Player
	// ===================================================================================== //
private:

	MemoryPoolTls<Player> playerPool_;
	std::unordered_map<uint64_t, Player*> sessionIdToPlayer_;
	std::unordered_map<int64_t, Player*> playerMap_;
	std::mutex mapLock_;

	constexpr static int SECTOR_WIDTH = 50;
	constexpr static int SECTOR_HEIGHT = 50;
	constexpr static int dx[3] = { 0, 1, -1 };
	constexpr static int dy[3] = { 0, 1, -1 };

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	bool CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey) override;
	bool CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY) override;
	bool CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId) override;

	RpcProxy rpc_;

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_dupLogin_ = 0;

	// ===================================================================================== //
	// Group
	// ===================================================================================== //
private:

	MapGroup* SectorToMapGroup(unsigned short x, unsigned short y);

	std::vector< std::unique_ptr<MapGroup>> mapGroups_;
	constexpr static int MAP_GROUP_MAX = 4;
};
