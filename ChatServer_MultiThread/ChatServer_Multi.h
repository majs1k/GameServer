#pragma once
#include <list>
#include <unordered_map>

#include "Network/NetServer.h"
#include "Utils/Packet.h"
#include "Utils/MemoryPoolTls.h"

#include "CommonProtocol.h"
#include "RpcModule.h"
#include "RPC/RpcStub.h"
#include "Rpc/RpcProxy.h"

#include "LoginGroup.h"
#include "MapGroup.h"
#include "Player.h"


class ChatServer_Multi : public NetServer
{
	friend class LoginGroup;
	friend class MapGroup;

public:

	ChatServer_Multi();
	~ChatServer_Multi();

private:

	bool OnConnectionRequest(const std::string& ip, int port) override;
	void OnAccept(uint64_t sessionId) override;
	void OnRelease(uint64_t sessionId) override;
	void OnRecv(uint64_t sessionId, Packet* packet) override;
	void Monitoring() override;

	// ===================================================================================== //
	// Player
	// ===================================================================================== //
private:

	MemoryPoolTls<Player> playerPool_;

	// ===================================================================================== //
	// Group
	// ===================================================================================== //

public:

	MapGroup* SectorToMapGroup(unsigned short x, unsigned short y)
	{
		if (0 <= x && x < 25 && 0 <= y && y < 25)
			return  mapGroup0_;
		else if (25 <= x && x < 50 && 0 <= y && y < 25)
			return mapGroup1_;
		else if (0 <= x && x < 25 && 25 <= y && y < 50)
			return mapGroup2_;
		else if (25 <= x && x < 50 && 25 <= y && y < 50)
			return mapGroup3_;
		else
			return nullptr;
	}

private:

	LoginGroup* loginGroup_;
	MapGroup* mapGroup0_;
	MapGroup* mapGroup1_;
	MapGroup* mapGroup2_;
	MapGroup* mapGroup3_;

	std::unordered_map<uint64_t, Player*> tempSessionIdToPlayerMap_;
	std::mutex tempLock_;
	std::unordered_map<int64_t, Player*> globalPlayerMap_;

	constexpr static int SECTOR_WIDTH = 50;
	constexpr static int SECTOR_HEIGHT = 50;
	constexpr static int dx[3] = { 0, 1, -1 };
	constexpr static int dy[3] = { 0, 1, -1 };
};
