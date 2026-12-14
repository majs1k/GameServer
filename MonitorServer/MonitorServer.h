#pragma once
#include "Network/LanServer.h"
#include "Network/NetServer.h"
#include "Utils/Packet.h"
#include "Utils/MemoryPool.h"

#include "CommonProtocol.h"
#include "RpcModule.h"

#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"
#include "Utils/Monitor.h"
#include "Database/MySQL.h"

#include "Utils/TickController.h"


int MONITOR_DATA_TYPE_LOGIN_SERVER_RUN = 0;
int MONITOR_DATA_TYPE_LOGIN_SERVER_CPU = 0;
int MONITOR_DATA_TYPE_LOGIN_SERVER_MEM = 0;
int MONITOR_DATA_TYPE_LOGIN_SESSION = 0;
int MONITOR_DATA_TYPE_LOGIN_AUTH_TPS = 0;
int MONITOR_DATA_TYPE_LOGIN_PACKET_POOL = 0;

int TIME_LOGIN_SERVER_RUN = 0;
int TIME_LOGIN_SERVER_CPU = 0;
int TIME_LOGIN_SERVER_MEM = 0;
int TIME_LOGIN_SESSION = 0;
int TIME_LOGIN_AUTH_TPS = 0;
int TIME_LOGIN_PACKET_POOL = 0;


int MONITOR_DATA_TYPE_CHAT_SERVER_RUN = 0;
int MONITOR_DATA_TYPE_CHAT_SERVER_CPU = 0;
int MONITOR_DATA_TYPE_CHAT_SERVER_MEM = 0;
int MONITOR_DATA_TYPE_CHAT_SESSION = 0;
int MONITOR_DATA_TYPE_CHAT_PLAYER = 0;
int MONITOR_DATA_TYPE_CHAT_UPDATE_TPS = 0;
int MONITOR_DATA_TYPE_CHAT_PACKET_POOL = 0;
int MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL = 0;

int TIME_CHAT_SERVER_RUN = 0;
int TIME_CHAT_SERVER_CPU = 0;
int TIME_CHAT_SERVER_MEM = 0;
int TIME_CHAT_SESSION = 0;
int TIME_CHAT_PLAYER = 0;
int TIME_CHAT_UPDATE_TPS = 0;
int TIME_CHAT_PACKET_POOL = 0;
int TIME_CHAT_UPDATEMSG_POOL = 0;

// GameServer 모니터링 데이터
int MONITOR_DATA_TYPE_GAME_SERVER_RUN = 0;
int MONITOR_DATA_TYPE_GAME_SERVER_CPU = 0;
int MONITOR_DATA_TYPE_GAME_SERVER_MEM = 0;
int MONITOR_DATA_TYPE_GAME_SESSION = 0;
int MONITOR_DATA_TYPE_GAME_AUTH_PLAYER = 0;
int MONITOR_DATA_TYPE_GAME_GAME_PLAYER = 0;
int MONITOR_DATA_TYPE_GAME_ACCEPT_TPS = 0;
int MONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS = 0;
int MONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS = 0;
int MONITOR_DATA_TYPE_GAME_DB_WRITE_TPS = 0;
int MONITOR_DATA_TYPE_GAME_DB_WRITE_MSG = 0;
int MONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS = 0;
int MONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS = 0;
int MONITOR_DATA_TYPE_GAME_PACKET_POOL = 0;

// GameServer 시간
int TIME_GAME_SERVER_RUN = 0;
int TIME_GAME_SERVER_CPU = 0;
int TIME_GAME_SERVER_MEM = 0;
int TIME_GAME_SESSION = 0;
int TIME_GAME_AUTH_PLAYER = 0;
int TIME_GAME_GAME_PLAYER = 0;
int TIME_GAME_ACCEPT_TPS = 0;
int TIME_GAME_PACKET_RECV_TPS = 0;
int TIME_GAME_PACKET_SEND_TPS = 0;
int TIME_GAME_DB_WRITE_TPS = 0;
int TIME_GAME_DB_WRITE_MSG = 0;
int TIME_GAME_AUTH_THREAD_FPS = 0;
int TIME_GAME_GAME_THREAD_FPS = 0;
int TIME_GAME_PACKET_POOL = 0;

struct MonitorStat
{
	long long sum = 0;
	long long count = 0;

	int min = (std::numeric_limits<int>::max)();
	int max = (std::numeric_limits<int>::min)();

	void Add(int value)
	{
		sum += value;
		count++;

		if (value < min)
			min = value;

		if (value > max)
			max = value;
	}

	void Reset()
	{
		sum = 0;
		count = 0;
		min = (std::numeric_limits<int>::max)();
		max = (std::numeric_limits<int>::min)();
	}
};

// LoginServer 통계
MonitorStat loginServerRunStat_;
MonitorStat loginServerCpuStat_;
MonitorStat loginServerMemStat_;
MonitorStat loginSessionStat_;
MonitorStat loginAuthTpsStat_;
MonitorStat loginPacketPoolStat_;

// ChatServer 통계
MonitorStat chatServerRunStat_;
MonitorStat chatServerCpuStat_;
MonitorStat chatServerMemStat_;
MonitorStat chatSessionStat_;
MonitorStat chatPlayerStat_;
MonitorStat chatUpdateTpsStat_;
MonitorStat chatPacketPoolStat_;
MonitorStat chatUpdateMsgPoolStat_;

// GameServer 통계
MonitorStat gameServerRunStat_;
MonitorStat gameServerCpuStat_;
MonitorStat gameServerMemStat_;
MonitorStat gameSessionStat_;
MonitorStat gameAuthPlayerStat_;
MonitorStat gameGamePlayerStat_;
MonitorStat gameAcceptTpsStat_;
MonitorStat gamePacketRecvTpsStat_;
MonitorStat gamePacketSendTpsStat_;
MonitorStat gameDbWriteTpsStat_;
MonitorStat gameDbWriteMsgStat_;
MonitorStat gameAuthThreadFpsStat_;
MonitorStat gameGameThreadFpsStat_;
MonitorStat gamePacketPoolStat_;

class MonitorLanServer;


class MonitorNetServer : public NetServer, public RpcStub
{
	friend class MonitorLanServer;

public:

	MonitorNetServer()
	{
		proxy_.owner_ = this;
		rpcDispatcher_.stub_ = this;

		contentsThread_ = std::thread(ContentsThread, this);
	}

	~MonitorNetServer()
	{
		contentsThread_.join();
	}

private:

	bool OnConnectionRequest(const std::string& ip, int port) override
	{
		return true;
	}

	void OnAccept(uint64_t sessionId) override
	{
		printf("monitoring tool connected\n");
	}

	void OnRelease(uint64_t sessionId) override
	{
		printf("monitoring tool released\n");
	}

	void OnRecv(uint64_t sessionId, Packet* packet) override
	{
		unsigned short type;
		*packet >> type;

		bool success;

		success = rpcDispatcher_.DispatchPacket(sessionId, packet, type);

		if (!success)
		{
			Disconnect(sessionId);
		}
	}

	// ===================================================================================== //
	// Monitor
	// ===================================================================================== //
private:

	void Monitoring() override {}

	CpuUsage cpuUsage;
	Monitor monitor{ "MonitorServer" };

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	bool CS_MONITOR_REQ_TOOL_LOGIN(uint64_t sessionId, MonitorLoginKey& loginKey) override
	{
		/// token에 널문자가 없기 때문에 문자열이 아닌 메모리 자체를 비교해야함
		if (memcmp(loginKey.loginKey_, LOGIN_KEY.c_str(), sizeof(MonitorLoginKey)) != 0)
		{
			__debugbreak();

			Disconnect(sessionId);
		}

		monitorToolIds_.push_back(sessionId);

		proxy_.SC_MONITOR_RES_TOOL_LOGIN(sessionId, dfMONITOR_TOOL_LOGIN_OK);
		return true;
	}

	RpcProxy proxy_;

	// ===================================================================================== //
	// Contents
	// ===================================================================================== //
private:

	static void ContentsThread(MonitorNetServer* server)
	{
		server->Update();
	}

	void Update()
	{
		TickController tickController(1);

		while (1)
		{
			cpuUsage.UpdateCpuTime();
			monitor.Update();

			int t = static_cast<int>(time(nullptr));

			for (auto& sessionId : monitorToolIds_)
			{
				proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_CPU_TOTAL, static_cast<int>(cpuUsage.ProcessorTotal()), t);
				proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_NONPAGED_MEMORY, static_cast<int>(monitor.NonpagedPoolMB()), t);
				proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_NETWORK_RECV, static_cast<int>(monitor.NetworkRecvKB()), t);
				proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_NETWORK_SEND, static_cast<int>(monitor.NetworkSendKB()), t);
				proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_AVAILABLE_MEMORY, static_cast<int>(monitor.AvailMemoryMB()), t);
			}

			//Sleep(1000);
			tickController.Update();
		}
	}

	std::thread contentsThread_;

	std::vector<uint64_t> monitorToolIds_;
	const std::string LOGIN_KEY = "ajfw@!cv980dSZ[fje#@fdj123948djf";
};


class MonitorLanServer : public LanServer
{
public:

	MonitorNetServer* netServer_ = nullptr;

	MonitorLanServer()
	{
		writeThread_ = std::thread(WriteThread, this);

		CreateTable();
	}

	~MonitorLanServer()
	{
		writeThread_.join();
	}

private:

	bool OnConnectionRequest(const std::string& ip, int port) override
	{
		return true;
	}

	void OnAccept(uint64_t sessionId) override
	{
		printf("server connected\n");
	}

	void OnRelease(uint64_t sessionId) override
	{
		printf("server released\n");
	}

	void OnRecv(uint64_t sessionId, Packet* packet) override
	{
		unsigned short type;
		*packet >> type;

		bool success;

		{
			std::lock_guard<std::mutex> lock(contentsLock_);

			success = DispatchPacket(sessionId, packet, type);
		}

		if (!success)
		{
			Disconnect(sessionId);
		}
	}

	void Monitoring() override {}

	// ===================================================================================== //
	// RPC
	// ===================================================================================== //
private:

	bool DispatchPacket(uint64_t sessionId, Packet* packet, unsigned short type)
	{
		switch (type)
		{
		case 20001:
		{
			int serverNo;

			*packet >> serverNo;

			if (packet->IsError())
				return false;

			return SS_MONITOR_REQ_LOGIN(sessionId, serverNo);
		}
		case 20002:
		{
			byte dataType;
			int dataValue;
			int timeStamp;

			*packet >> dataType >> dataValue >> timeStamp;

			if (packet->IsError())
				return false;

			return SS_MONITOR_REQ_UPDATE(sessionId, dataType, dataValue, timeStamp);
		}
		default:
		{
			return false;
		}
		}
	}

	bool SS_MONITOR_REQ_LOGIN(uint64_t sessionId, int serverNo)
	{
		return true;
	}

	bool SS_MONITOR_REQ_UPDATE(uint64_t sessionId, byte dataType, int dataValue, int timeStamp)
	{
		switch (dataType)
		{
		case dfMONITOR_DATA_TYPE_LOGIN_SERVER_RUN:

			loginServerRunStat_.Add(dataValue);

			MONITOR_DATA_TYPE_LOGIN_SERVER_RUN = dataValue;
			TIME_LOGIN_SERVER_RUN = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_RUN, MONITOR_DATA_TYPE_LOGIN_SERVER_RUN, TIME_LOGIN_SERVER_RUN);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU:

			loginServerCpuStat_.Add(dataValue);

			MONITOR_DATA_TYPE_LOGIN_SERVER_CPU = dataValue;
			TIME_LOGIN_SERVER_CPU = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU, MONITOR_DATA_TYPE_LOGIN_SERVER_CPU, TIME_LOGIN_SERVER_CPU);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM:

			loginServerMemStat_.Add(dataValue);

			MONITOR_DATA_TYPE_LOGIN_SERVER_MEM = dataValue;
			TIME_LOGIN_SERVER_MEM = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM, MONITOR_DATA_TYPE_LOGIN_SERVER_MEM, TIME_LOGIN_SERVER_MEM);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_SESSION:

			loginSessionStat_.Add(dataValue);

			MONITOR_DATA_TYPE_LOGIN_SESSION = dataValue;
			TIME_LOGIN_SESSION = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SESSION, MONITOR_DATA_TYPE_LOGIN_SESSION, TIME_LOGIN_SESSION);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS:

			loginAuthTpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_LOGIN_AUTH_TPS = dataValue;
			TIME_LOGIN_AUTH_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS, MONITOR_DATA_TYPE_LOGIN_AUTH_TPS, TIME_LOGIN_AUTH_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL:

			loginPacketPoolStat_.Add(dataValue);

			MONITOR_DATA_TYPE_LOGIN_PACKET_POOL = dataValue;
			TIME_LOGIN_PACKET_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL, MONITOR_DATA_TYPE_LOGIN_PACKET_POOL, TIME_LOGIN_PACKET_POOL);
			}

			break;


			// ============================================
			// ChatServer
			// ============================================

		case dfMONITOR_DATA_TYPE_CHAT_SERVER_RUN:

			chatServerRunStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_SERVER_RUN = dataValue;
			TIME_CHAT_SERVER_RUN = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_RUN, MONITOR_DATA_TYPE_CHAT_SERVER_RUN, TIME_CHAT_SERVER_RUN);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU:

			chatServerCpuStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_SERVER_CPU = dataValue;
			TIME_CHAT_SERVER_CPU = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU, MONITOR_DATA_TYPE_CHAT_SERVER_CPU, TIME_CHAT_SERVER_CPU);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM:

			chatServerMemStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_SERVER_MEM = dataValue;
			TIME_CHAT_SERVER_MEM = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM, MONITOR_DATA_TYPE_CHAT_SERVER_MEM, TIME_CHAT_SERVER_MEM);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_SESSION:

			chatSessionStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_SESSION = dataValue;
			TIME_CHAT_SESSION = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SESSION, MONITOR_DATA_TYPE_CHAT_SESSION, TIME_CHAT_SESSION);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_PLAYER:

			chatPlayerStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_PLAYER = dataValue;
			TIME_CHAT_PLAYER = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_PLAYER, MONITOR_DATA_TYPE_CHAT_PLAYER, TIME_CHAT_PLAYER);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS:

			chatUpdateTpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_UPDATE_TPS = dataValue;
			TIME_CHAT_UPDATE_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS, MONITOR_DATA_TYPE_CHAT_UPDATE_TPS, TIME_CHAT_UPDATE_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL:

			chatPacketPoolStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_PACKET_POOL = dataValue;
			TIME_CHAT_PACKET_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL, MONITOR_DATA_TYPE_CHAT_PACKET_POOL, TIME_CHAT_PACKET_POOL);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL:

			chatUpdateMsgPoolStat_.Add(dataValue);

			MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL = dataValue;
			TIME_CHAT_UPDATEMSG_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, TIME_CHAT_UPDATEMSG_POOL);
			}

			break;


			// ============================================
			// GameServer
			// ============================================

		case dfMONITOR_DATA_TYPE_GAME_SERVER_RUN:

			gameServerRunStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_SERVER_RUN = dataValue;
			TIME_GAME_SERVER_RUN = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_SERVER_RUN, MONITOR_DATA_TYPE_GAME_SERVER_RUN, TIME_GAME_SERVER_RUN);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_SERVER_CPU:

			gameServerCpuStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_SERVER_CPU = dataValue;
			TIME_GAME_SERVER_CPU = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_SERVER_CPU, MONITOR_DATA_TYPE_GAME_SERVER_CPU, TIME_GAME_SERVER_CPU);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_SERVER_MEM:

			gameServerMemStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_SERVER_MEM = dataValue;
			TIME_GAME_SERVER_MEM = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_SERVER_MEM, MONITOR_DATA_TYPE_GAME_SERVER_MEM, TIME_GAME_SERVER_MEM);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_SESSION:

			gameSessionStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_SESSION = dataValue;
			TIME_GAME_SESSION = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_SESSION, MONITOR_DATA_TYPE_GAME_SESSION, TIME_GAME_SESSION);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_AUTH_PLAYER:

			gameAuthPlayerStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_AUTH_PLAYER = dataValue;
			TIME_GAME_AUTH_PLAYER = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_AUTH_PLAYER, MONITOR_DATA_TYPE_GAME_AUTH_PLAYER, TIME_GAME_AUTH_PLAYER);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_GAME_PLAYER:

			gameGamePlayerStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_GAME_PLAYER = dataValue;
			TIME_GAME_GAME_PLAYER = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_GAME_PLAYER, MONITOR_DATA_TYPE_GAME_GAME_PLAYER, TIME_GAME_GAME_PLAYER);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_ACCEPT_TPS:

			gameAcceptTpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_ACCEPT_TPS = dataValue;
			TIME_GAME_ACCEPT_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_ACCEPT_TPS, MONITOR_DATA_TYPE_GAME_ACCEPT_TPS, TIME_GAME_ACCEPT_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS:

			gamePacketRecvTpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS = dataValue;
			TIME_GAME_PACKET_RECV_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS, MONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS, TIME_GAME_PACKET_RECV_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS:

			gamePacketSendTpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS = dataValue;
			TIME_GAME_PACKET_SEND_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS, MONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS, TIME_GAME_PACKET_SEND_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_DB_WRITE_TPS:

			gameDbWriteTpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_DB_WRITE_TPS = dataValue;
			TIME_GAME_DB_WRITE_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_DB_WRITE_TPS, MONITOR_DATA_TYPE_GAME_DB_WRITE_TPS, TIME_GAME_DB_WRITE_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_DB_WRITE_MSG:

			gameDbWriteMsgStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_DB_WRITE_MSG = dataValue;
			TIME_GAME_DB_WRITE_MSG = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_DB_WRITE_MSG, MONITOR_DATA_TYPE_GAME_DB_WRITE_MSG, TIME_GAME_DB_WRITE_MSG);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS:

			gameAuthThreadFpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS = dataValue;
			TIME_GAME_AUTH_THREAD_FPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS, MONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS, TIME_GAME_AUTH_THREAD_FPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS:

			gameGameThreadFpsStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS = dataValue;
			TIME_GAME_GAME_THREAD_FPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS, MONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS, TIME_GAME_GAME_THREAD_FPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_GAME_PACKET_POOL:

			gamePacketPoolStat_.Add(dataValue);

			MONITOR_DATA_TYPE_GAME_PACKET_POOL = dataValue;
			TIME_GAME_PACKET_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->proxy_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_GAME_PACKET_POOL, MONITOR_DATA_TYPE_GAME_PACKET_POOL, TIME_GAME_PACKET_POOL);
			}

			break;

		default:
			__debugbreak();
		}

		return true;
	}

	void CreateTable()
	{
		//mysql_.Execute(
		//	"DROP TABLE users;"
		//);

		mysql_.Execute(
			"CREATE TABLE IF NOT EXISTS monitorlog ("
			"no BIGINT NOT NULL AUTO_INCREMENT,"
			"logtime DATETIME,"
			"serverno INT NOT NULL,"
			"type INT NOT NULL,"
			"avr DOUBLE,"
			"min DOUBLE,"
			"max DOUBLE,"
			"PRIMARY KEY (no)"
			")"
		);
	}

	static void WriteThread(MonitorLanServer* server)
	{
		server->WriteFunc();
	}

	void WriteFunc()
	{
		TickController tickController(1);
		int count = 0;
		int cycle = 60 * 10;

		while (1)
		{
			count++;

			if (count % cycle == 0)
			{
				// 일정 시간 기준으로 모니터링 로그 찍음 (현재 10분)
				{
					std::lock_guard<std::mutex> lock(contentsLock_);

					// ============================================
					// LoginServer (serverno = 1)
					// ============================================

					{
						std::string query =
							"INSERT INTO monitorlog "
							"(logtime, serverno, type, avr, min, max) VALUES ";

						bool first = true;

						std::pair<int, MonitorStat*> stats[] =
						{
							{ dfMONITOR_DATA_TYPE_LOGIN_SERVER_RUN, &loginServerRunStat_ },
							{ dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU, &loginServerCpuStat_ },
							{ dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM, &loginServerMemStat_ },
							{ dfMONITOR_DATA_TYPE_LOGIN_SESSION, &loginSessionStat_ },
							{ dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS, &loginAuthTpsStat_ },
							{ dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL, &loginPacketPoolStat_ }
						};

						for (auto& [type, stat] : stats)
						{
							if (stat->count == 0)
								continue;

							if (!first)
								query += ", ";

							double avr = static_cast<double>(stat->sum) / stat->count;

							query += "(NOW(), 1, "
								+ std::to_string(type) + ", "
								+ std::to_string(avr) + ", "
								+ std::to_string(stat->min) + ", "
								+ std::to_string(stat->max) + ")";

							first = false;

							stat->Reset();
						}

						if (!first)
							mysql_.Execute(query.c_str());
					}


					// ============================================
					// ChatServer (serverno = 2)
					// ============================================

					{
						std::string query =
							"INSERT INTO monitorlog "
							"(logtime, serverno, type, avr, min, max) VALUES ";

						bool first = true;

						std::pair<int, MonitorStat*> stats[] =
						{
							{ dfMONITOR_DATA_TYPE_CHAT_SERVER_RUN, &chatServerRunStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU, &chatServerCpuStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM, &chatServerMemStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_SESSION, &chatSessionStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_PLAYER, &chatPlayerStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS, &chatUpdateTpsStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL, &chatPacketPoolStat_ },
							{ dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, &chatUpdateMsgPoolStat_ }
						};

						for (auto& [type, stat] : stats)
						{
							if (stat->count == 0)
								continue;

							if (!first)
								query += ", ";

							double avr = static_cast<double>(stat->sum) / stat->count;

							query += "(NOW(), 2, "
								+ std::to_string(type) + ", "
								+ std::to_string(avr) + ", "
								+ std::to_string(stat->min) + ", "
								+ std::to_string(stat->max) + ")";

							first = false;

							stat->Reset();
						}

						if (!first)
							mysql_.Execute(query.c_str());
					}

					// ============================================
					// GameServer (serverno = 3)
					// ============================================

					{
						std::string query =
							"INSERT INTO monitorlog "
							"(logtime, serverno, type, avr, min, max) VALUES ";

						bool first = true;

						std::pair<int, MonitorStat*> stats[] =
						{
							{ dfMONITOR_DATA_TYPE_GAME_SERVER_RUN, &gameServerRunStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_SERVER_CPU, &gameServerCpuStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_SERVER_MEM, &gameServerMemStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_SESSION, &gameSessionStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_AUTH_PLAYER, &gameAuthPlayerStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_GAME_PLAYER, &gameGamePlayerStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_ACCEPT_TPS, &gameAcceptTpsStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_PACKET_RECV_TPS, &gamePacketRecvTpsStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_PACKET_SEND_TPS, &gamePacketSendTpsStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_DB_WRITE_TPS, &gameDbWriteTpsStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_DB_WRITE_MSG, &gameDbWriteMsgStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_AUTH_THREAD_FPS, &gameAuthThreadFpsStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_GAME_THREAD_FPS, &gameGameThreadFpsStat_ },
							{ dfMONITOR_DATA_TYPE_GAME_PACKET_POOL, &gamePacketPoolStat_ }
						};

						for (auto& [type, stat] : stats)
						{
							if (stat->count == 0)
								continue;

							if (!first)
								query += ", ";

							double avr = static_cast<double>(stat->sum) / stat->count;

							query += "(NOW(), 3, "
								+ std::to_string(type) + ", "
								+ std::to_string(avr) + ", "
								+ std::to_string(stat->min) + ", "
								+ std::to_string(stat->max) + ")";

							first = false;

							stat->Reset();
						}

						if (!first)
							mysql_.Execute(query.c_str());
					}
				}
			}

			//Sleep(1000);
			tickController.Update();
		}
	}

	MySQL mysql_;

	std::thread writeThread_;

	std::mutex contentsLock_;
};
