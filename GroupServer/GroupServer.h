#pragma once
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

	RpcProxy proxy_;

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_dupLogin_ = 0;

	//bool CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version) override;
	//bool CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick) override;

	// ===================================================================================== //
	// Group
	// ===================================================================================== //
private:

	AuthGroup* authGroup_;
	GameGroup* gameGroup_;
};
