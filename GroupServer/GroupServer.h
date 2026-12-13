#pragma once
#pragma comment(lib, "mysqlcppconn.lib")
#pragma comment(lib, "hiredis.lib")

#include <list>
#include <unordered_map>

#include "Network/NetServer.h"

#include "CommonProtocol.h"
#include "RpcModule.h"
#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"

#include "AuthGroup.h"
#include "GameGroup.h"

#include "MonitorClient.h"
#include "Utils/Monitor.h"


class GroupServer : public NetServer, public RpcStub
{
	friend class AuthGroup;
	friend class GameGroup;

public:

	GroupServer();
	~GroupServer();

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
	Monitor monitor{ "GroupServer" };

	MonitorClient monitorClient_;
	bool isConnectedMonitor_ = false;

	// ===================================================================================== //
	// Player
	// ===================================================================================== //
private:

	//MemoryPool<Player> playerPool_;
	std::unordered_map<uint64_t, int64_t> sessionIdToPlayerId_;
	std::mutex hashmapLock_;

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	RpcProxy rpc_;

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_dupLogin_ = 0;

	// ===================================================================================== //
	// Group
	// ===================================================================================== //
private:

	AuthGroup* authGroup_;

	constexpr static int GROUP_MAX = 1;

	//GameGroup* gameGroup_;
	std::vector<GameGroup*> gameGroups_;
};
