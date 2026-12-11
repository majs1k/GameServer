#pragma once
#pragma comment(lib, "mysqlcppconn.lib")
#pragma comment(lib, "hiredis.lib")

#include <list>
#include <unordered_map>

#include "Network/NetServer.h"
#include "Utils/Packet.h"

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
	// RPC
	// ===================================================================================== //
private:

	//bool CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey) override;

	RpcProxy rpc_;

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_dupLogin_ = 0;

	// ===================================================================================== //
	// Group
	// ===================================================================================== //
private:

	AuthGroup* authGroup_;
	GameGroup* gameGroup_;
};
