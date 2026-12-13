#pragma once
#include "Utils/Group.h"
#include "RpcModule.h"

#include "RPC/RpcStub.h"

class GroupServer;


class AuthGroup : public Group, public RpcStub
{
	friend class GroupServer;

public:

	AuthGroup(GroupServer* server);

	bool OnGroupJoin(uint64_t sessionId);
	bool OnGroupLeave(uint64_t sessionId);
	void OnGroupUpdate();

	bool CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version) override;

private:

	GroupServer* server_;
	std::atomic<int> count_player_ = 0;
};
