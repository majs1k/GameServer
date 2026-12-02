#include "TestClient.h"
#include "Utils/Packet.h"


void TestClient::OnConnect(uint64_t sessionId)
{
}

void TestClient::OnRelease(uint64_t sessionId)
{
}

void TestClient::OnRecv(uint64_t sessionId, Packet* packet)
{
	int64_t data;
	*packet >> data;

	std::cout << data << std::endl;
}

void TestClient::SendTestNum()
{
	static int64_t seed_;

	Packet* packet2 = packetPool_.Alloc();
	packet2->Initialize(sizeof(LAN_HEADER));

	*packet2 << seed_++;

	SendPacket(0, packet2);

	packet2->Free();
}
