#pragma once
#include "Network/LanClient.h"
#include "Utils/Packet.h"

#include "CommonProtocol.h"


class MonitorClient : public LanClient
{
private:

	void OnConnect(uint64_t sessionId) override
	{
		SS_MONITOR_REQ_LOGIN(0, 0);
	}

	void OnRelease(uint64_t sessionId) override
	{
	}

	void OnRecv(uint64_t sessionId, Packet* packet) override
	{
	}

	// ===================================================================================== //
	// Protocol
	// ===================================================================================== //

public:

	void SS_MONITOR_REQ_LOGIN(uint64_t sessionId, int serverNo)
	{
		Packet* packet = packetPool_.Alloc();
		packet->Initialize(sizeof(LAN_HEADER));

		*packet << static_cast<unsigned short>(20001);
		*packet << serverNo;

		SendPacket(sessionId, packet);

		packet->Free();
	}

	void SS_MONITOR_REQ_UPDATE(uint64_t sessionId, byte dataType, int dataValue, int timeStamp)
	{
		Packet* packet = packetPool_.Alloc();
		packet->Initialize(sizeof(LAN_HEADER));

		*packet << static_cast<unsigned short>(20002);
		*packet << dataType << dataValue << timeStamp;

		SendPacket(sessionId, packet);

		packet->Free();
	}
};
