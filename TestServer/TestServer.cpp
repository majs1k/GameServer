#include "TestServer.h"
#include "Utils/Packet.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"
#include <Windows.h>


TestServer::TestServer()
{
	contentsThread_ = std::thread(ContentsThread, this);
}

TestServer::~TestServer()
{
	contentsThread_.join();
}

bool TestServer::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void TestServer::OnAccept(uint64_t sessionId)
{
	//Packet* packet = new Packet();
	Packet* packet = packetPool_.Alloc();
	packet->Initialize(sizeof(LAN_HEADER));

	uint64_t data = 0x7fffffffffffffff;

	*packet << data;

	SendPacket(sessionId, packet);

	packet->Free();
}

void TestServer::OnRelease(uint64_t sessionId)
{

}

void TestServer::OnRecv(uint64_t sessionId, Packet* packet)
{
	/// IO 스레드에서 패킷 처리
	if (!PacketProc(sessionId, packet))
	{
		Disconnect(sessionId);
	}

	/// 로직 스레드에서 패킷 처리
	//Message* message = messagePool_.Alloc();

	//message->Initialize(sessionId, packet, 0);

	//packet->AddRef();
	//messageQueue_.Enqueue(message);
}

void TestServer::ContentsThread(TestServer* server)
{
	while (!server->shutdown_)
	{
		server->ProcessMessageQueue();
	}
}

void TestServer::ProcessMessageQueue()
{
	while (1)
	{
		Message* message;
		bool ret = messageQueue_.Dequeue(message);

		if (ret == false)
			break;

		uint64_t sessionId = message->sessionId_;
		Packet* packet = message->packet_;
		ushort protocol = message->protocol_;

		if (!PacketProc(sessionId, packet))
		{
			Disconnect(sessionId);
		}

		if (packet != nullptr)
		{
			packet->Free();
		}

		messagePool_.Free(message);
	}
}

bool TestServer::PacketProc(uint64_t sessionId, Packet* packet)
{
	uint64_t data;
	*packet >> data;

	if (packet->IsError())
		return false;

	Packet* packet2 = packetPool_.Alloc();
	packet2->Initialize(sizeof(LAN_HEADER));

	*packet2 << data;

	SendPacket(sessionId, packet2);

	packet2->Free();

	return true;
}

void TestServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);

	printf("---------------------------\n");
	printf("         TEST SERVER\n");
	printf("---------------------------\n");

	printf("%14s : %10d\n", "Session", sessionCount_.load());
	printf("%14s : %10d\n", "Accept", count_accept_.load());
	printf("%14s : %10d\n", "Discon", count_disconnect_.load());
	printf("%14s : %10d\n", "Timeout", count_recv_timeout_.load());
	printf("%14s : %10d / %2d\n", "Worker", count_worker_.load(), workerMax_);
	printf("%14s : %10d\n\n", "MessageQ", messageQueue_.Size());

	printf("%14s : %10d\n", "Accept TPS", tps_accept);
	printf("%14s : %10d\n", "RecvM TPS", tps_recv);
	printf("%14s : %10d\n", "SendM TPS", tps_send);

	printf("%14s : %10d\n", "Packet Pool", packetPool_.Capacity());
}
