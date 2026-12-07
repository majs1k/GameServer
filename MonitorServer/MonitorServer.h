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

int MONITOR_DATA_TYPE_LOGIN_SERVER_CPU = 0;
int MONITOR_DATA_TYPE_LOGIN_SERVER_MEM = 0;
int MONITOR_DATA_TYPE_LOGIN_SESSION = 0;
int MONITOR_DATA_TYPE_LOGIN_AUTH_TPS = 0;
int MONITOR_DATA_TYPE_LOGIN_PACKET_POOL = 0;

int MONITOR_DATA_TYPE_CHAT_SERVER_CPU = 0;
int MONITOR_DATA_TYPE_CHAT_SERVER_MEM = 0;
int MONITOR_DATA_TYPE_CHAT_SESSION = 0;
int MONITOR_DATA_TYPE_CHAT_PLAYER = 0;
int MONITOR_DATA_TYPE_CHAT_UPDATE_TPS = 0;
int MONITOR_DATA_TYPE_CHAT_PACKET_POOL = 0;
int MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL = 0;

int TIME_LOGIN_SERVER_CPU = 0;
int TIME_LOGIN_SERVER_MEM = 0;
int TIME_LOGIN_SESSION = 0;
int TIME_LOGIN_AUTH_TPS = 0;
int TIME_LOGIN_PACKET_POOL = 0;

int TIME_CHAT_SERVER_CPU = 0;
int TIME_CHAT_SERVER_MEM = 0;
int TIME_CHAT_SESSION = 0;
int TIME_CHAT_PLAYER = 0;
int TIME_CHAT_UPDATE_TPS = 0;
int TIME_CHAT_PACKET_POOL = 0;
int TIME_CHAT_UPDATEMSG_POOL = 0;

class MonitorLanServer;

class MonitorNetServer : public NetServer, public RpcStub
{
	friend class MonitorLanServer;
public:

	MonitorNetServer()
	{
		rpc_.owner_ = this;
		rpcDispatcher_.stub_ = this;

		contentsThread_ = std::thread(ContentsThread, this);
	}

	~MonitorNetServer()
	{
		contentsThread_.join();
	}

private:

	bool OnConnectionRequest(const std::string& ip, int port) override { return true; }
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

		{
			std::lock_guard<std::mutex> lock(contentsLock_);
			
			success = rpcDispatcher_.DispatchPacket(sessionId, packet, type);
		}

		if (!success)
		{
			Disconnect(sessionId);
		}
	}

	void Monitoring() override {}

	// ===================================================================================== //
	// Monitor
	// ===================================================================================== //
private:

	CpuUsage cpuUsage;
	Monitor monitor;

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

		rpc_.SC_MONITOR_RES_TOOL_LOGIN(sessionId, dfMONITOR_TOOL_LOGIN_OK);
		return true;
	}

	const std::string LOGIN_KEY = "ajfw@!cv980dSZ[fje#@fdj123948djf";

	std::vector<uint64_t> monitorToolIds_;

	std::mutex contentsLock_;

	static void ContentsThread(MonitorNetServer* server)
	{
		server->Update();
	}

	void Update()
	{
		TickController tickController(1);

		while (1)
		{
			for (auto& sessionId : monitorToolIds_)
			{

				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU, MONITOR_DATA_TYPE_LOGIN_SERVER_CPU, TIME_LOGIN_SERVER_CPU);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM, MONITOR_DATA_TYPE_LOGIN_SERVER_MEM, TIME_LOGIN_SERVER_MEM);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SESSION, MONITOR_DATA_TYPE_LOGIN_SESSION, TIME_LOGIN_SESSION);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS, MONITOR_DATA_TYPE_LOGIN_AUTH_TPS, TIME_LOGIN_AUTH_TPS);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL, MONITOR_DATA_TYPE_LOGIN_PACKET_POOL, TIME_LOGIN_PACKET_POOL);

				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU, MONITOR_DATA_TYPE_CHAT_SERVER_CPU, TIME_CHAT_SERVER_CPU);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM, MONITOR_DATA_TYPE_CHAT_SERVER_MEM, TIME_CHAT_SERVER_MEM);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SESSION, MONITOR_DATA_TYPE_CHAT_SESSION, TIME_CHAT_SESSION);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_PLAYER, MONITOR_DATA_TYPE_CHAT_PLAYER, TIME_CHAT_PLAYER);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS, MONITOR_DATA_TYPE_CHAT_UPDATE_TPS, TIME_CHAT_UPDATE_TPS);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL, MONITOR_DATA_TYPE_CHAT_PACKET_POOL, TIME_CHAT_PACKET_POOL);
				//rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, TIME_CHAT_UPDATEMSG_POOL);

				cpuUsage.UpdateCpuTime();
				monitor.Update();

				int t = static_cast<int>(time(nullptr));

				rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_CPU_TOTAL, static_cast<int>(cpuUsage.ProcessorTotal()), t);
				rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_NONPAGED_MEMORY, static_cast<int>(monitor.NonpagedPoolMB()), t);
				rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_NETWORK_RECV, static_cast<int>(monitor.NetworkRecvKB()), t);
				rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_NETWORK_SEND, static_cast<int>(monitor.NetworkSendKB()), t);
				rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_MONITOR_AVAILABLE_MEMORY, static_cast<int>(monitor.AvailMemoryMB()), t);
			}

			//Sleep(1000);
			tickController.Update();
		}
	}

	std::thread contentsThread_;

	RpcProxy rpc_;
};



class MonitorLanServer : public LanServer
{
public:

	MonitorNetServer* netServer_ = nullptr;

	void SetNetServer(MonitorNetServer* server)
	{
		netServer_ = server;
	}

	MonitorLanServer()
	{
		writeThread_ = std::thread(WriteThread, this);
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
		printf("server connected: %llu\n", sessionId);
	}

	void OnRelease(uint64_t sessionId) override
	{
		printf("server released: %llu\n", sessionId);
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
		case dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU:

			MONITOR_DATA_TYPE_LOGIN_SERVER_CPU = dataValue;
			TIME_LOGIN_SERVER_CPU = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_CPU, MONITOR_DATA_TYPE_LOGIN_SERVER_CPU, TIME_LOGIN_SERVER_CPU);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM:

			MONITOR_DATA_TYPE_LOGIN_SERVER_MEM = dataValue;
			TIME_LOGIN_SERVER_MEM = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SERVER_MEM, MONITOR_DATA_TYPE_LOGIN_SERVER_MEM, TIME_LOGIN_SERVER_MEM);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_SESSION:

			MONITOR_DATA_TYPE_LOGIN_SESSION = dataValue;
			TIME_LOGIN_SESSION = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_SESSION, MONITOR_DATA_TYPE_LOGIN_SESSION, TIME_LOGIN_SESSION);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS:

			MONITOR_DATA_TYPE_LOGIN_AUTH_TPS = dataValue;
			TIME_LOGIN_AUTH_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_AUTH_TPS, MONITOR_DATA_TYPE_LOGIN_AUTH_TPS, TIME_LOGIN_AUTH_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL:

			MONITOR_DATA_TYPE_LOGIN_PACKET_POOL = dataValue;
			TIME_LOGIN_PACKET_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_LOGIN_PACKET_POOL, MONITOR_DATA_TYPE_LOGIN_PACKET_POOL, TIME_LOGIN_PACKET_POOL);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU:

			MONITOR_DATA_TYPE_CHAT_SERVER_CPU = dataValue;
			TIME_CHAT_SERVER_CPU = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_CPU, MONITOR_DATA_TYPE_CHAT_SERVER_CPU, TIME_CHAT_SERVER_CPU);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM:

			MONITOR_DATA_TYPE_CHAT_SERVER_MEM = dataValue;
			TIME_CHAT_SERVER_MEM = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SERVER_MEM, MONITOR_DATA_TYPE_CHAT_SERVER_MEM, TIME_CHAT_SERVER_MEM);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_SESSION:

			MONITOR_DATA_TYPE_CHAT_SESSION = dataValue;
			TIME_CHAT_SESSION = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_SESSION, MONITOR_DATA_TYPE_CHAT_SESSION, TIME_CHAT_SESSION);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_PLAYER:

			MONITOR_DATA_TYPE_CHAT_PLAYER = dataValue;
			TIME_CHAT_PLAYER = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_PLAYER, MONITOR_DATA_TYPE_CHAT_PLAYER, TIME_CHAT_PLAYER);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS:

			MONITOR_DATA_TYPE_CHAT_UPDATE_TPS = dataValue;
			TIME_CHAT_UPDATE_TPS = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_UPDATE_TPS, MONITOR_DATA_TYPE_CHAT_UPDATE_TPS, TIME_CHAT_UPDATE_TPS);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL:

			MONITOR_DATA_TYPE_CHAT_PACKET_POOL = dataValue;
			TIME_CHAT_PACKET_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_PACKET_POOL, MONITOR_DATA_TYPE_CHAT_PACKET_POOL, TIME_CHAT_PACKET_POOL);
			}

			break;

		case dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL:

			MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL = dataValue;
			TIME_CHAT_UPDATEMSG_POOL = timeStamp;

			for (auto& sessionId : netServer_->monitorToolIds_)
			{
				netServer_->rpc_.SC_MONITOR_RES_TOOL_UPDATE(sessionId, 0, dfMONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, MONITOR_DATA_TYPE_CHAT_UPDATEMSG_POOL, TIME_CHAT_UPDATEMSG_POOL);
			}

			break;

		default:
			__debugbreak();
		}

		return true;
	}

	static void WriteThread(MonitorLanServer* server)
	{
		// TODO: DB에 모니터링 정보 저장

		// TODO: 10분 단위
		Sleep(1000);
	}

	std::thread writeThread_;

	std::mutex contentsLock_;

};
