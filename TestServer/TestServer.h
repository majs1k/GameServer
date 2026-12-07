#pragma once
/// Å×½ºÆ®
#include "Network/LanServer.h"
#include "Utils/Packet.h"
#include "Utils/LockFreeQueue.h"
#include "Utils/LockQueue.h"


class TestServer : public LanServer
{
public:

	TestServer();
	~TestServer();

private:

	bool OnConnectionRequest(const std::string& ip, int port) override;
	void OnAccept(uint64_t sessionId) override;
	void OnRelease(uint64_t sessionId) override;
	void OnRecv(uint64_t sessionId, Packet* packet) override;
	void Monitoring() override;

	static void ContentsThread(TestServer* server);
	void ProcessMessageQueue();
	bool PacketProc(uint64_t sessionId, Packet* packet);

private:

	struct Message
	{
		uint64_t sessionId_;
		Packet* packet_;
		ushort protocol_;

	public:

		void Initialize(uint64_t sessionId, Packet* packet, ushort protocol)
		{
			sessionId_ = sessionId;
			packet_ = packet;
			protocol_ = protocol;
		}
	};

	std::thread contentsThread_;
	LockFreeQueue<Message*> messageQueue_;
	MemoryPoolTls<Message> messagePool_;
};
