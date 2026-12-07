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

#include "LoginGroup.h"
#include "MapGroup.h"
#include "Player.h"

#include "Utils/Monitor.h"


class ChatServer_Multi : public NetServer
{
	friend class LoginGroup;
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

	std::unordered_map<int64_t, Player*> globalPlayerMap_;
	MemoryPoolTls<Player> playerPool_;

	// ===================================================================================== //
	// Group
	// ===================================================================================== //
private:

	MapGroup* SectorToMapGroup(unsigned short x, unsigned short y);

	LoginGroup* loginGroup_;

	std::vector<MapGroup*> mapGroups_;
	constexpr static int MAP_GROUP_MAX = 4;

	std::unordered_map<uint64_t, Player*> tempSessionIdToPlayerMap_;
	std::mutex tempLock_;
};
