#pragma once
#include "Utils/Group.h"
#include "RPC/RpcStub.h"
#include "Player.h"
#include <unordered_map>

class ChatServer_Multi;


class MapGroup : public Group, public RpcStub
{
	friend class ChatServer_Multi;

public:

	MapGroup(ChatServer_Multi* server);

	bool OnGroupJoin(uint64_t sessionId) override;
	bool OnGroupLeave(uint64_t sessionId) override;
	void OnGroupUpdate() override;

	bool CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY) override;
	bool CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat) override;
	bool CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId) override;

private:

	constexpr static int SECTOR_WIDTH = 50;
	constexpr static int SECTOR_HEIGHT = 50;
	constexpr static int dx[3] = { 0, 1, -1 };
	constexpr static int dy[3] = { 0, 1, -1 };

	ChatServer_Multi* server_;

	std::unordered_map<uint64_t, Player*> sessionIdToPlayer_;
	std::unordered_map<int64_t, Player*> playerMap_;

	std::list<Player*> sector_[SECTOR_HEIGHT][SECTOR_WIDTH];
};
