#pragma once
#include "Network/NetServer.h"
#include "Database/MySQL.h"
#include "Database/Redis.h"

#include "CommonProtocol.h"
#include "RpcModule.h"

#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"

#include "MonitorClient.h"
#include "Utils/Monitor.h"


class LoginServer : public NetServer, public RpcStub
{
public:

	LoginServer();
	~LoginServer();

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
	Monitor monitor{ "LoginServer" };

	MonitorClient monitorClient_;
	bool isConnectedMonitor_ = false;

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	bool CS_LOGIN_REQ_LOGIN(uint64_t sessionId, int64_t userId, SessionKey& sessionKey) override;

	RpcProxy proxy_;

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_loginWait_ = 0;

	std::mutex loginMutex_;

	double loginTotal_ = 0.0;
	int loginCount_ = 0;
	double loginMin_ = 1'000'000.0;
	double loginMax_ = 0.0;

	int counter_ = 0;

	// ===================================================================================== //
	// DB
	// ===================================================================================== //
private:

	void CreateTable();

	MySQLTls mysql_;
	RedisTls redis_;
};
