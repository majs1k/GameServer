#pragma once
#include "Utils/Group.h"
#include "RpcModule.h"

#include "RPC/RpcStub.h"

class GroupServer;


class GameGroup : public Group, public RpcStub
{
	friend class GroupServer;

public:

	GameGroup(GroupServer* server);

	bool OnGroupJoin(uint64_t sessionId);
	bool OnGroupLeave(uint64_t sessionId);
	void OnGroupUpdate();

	bool CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick) override;
	bool CS_GAME_REQ_HEARTBEAT(uint64_t sessionId) override;

	GroupServer* server_;
	std::atomic<int> count_player_ = 0;
};
