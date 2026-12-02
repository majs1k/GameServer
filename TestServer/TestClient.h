#pragma once
#include "Network/LanClient.h"


class TestClient : public LanClient
{
public:

	void OnConnect(uint64_t sessionId) override;
	void OnRelease(uint64_t sessionId) override;
	void OnRecv(uint64_t sessionId, Packet* packet) override;

	void SendTestNum();
};
