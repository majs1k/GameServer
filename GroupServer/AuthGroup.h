#pragma once
#include "Utils/Group.h"
#include "RPC/RpcStub.h"
#include "RpcModule.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"

class GroupServer;


class AuthGroup : public Group, public RpcStub
{
	friend class GroupServer;

public:

	AuthGroup(GroupServer* server)
	{
		server_ = server;

		groupDispatcher_.stub_ = this;
	}

	bool OnGroupJoin(uint64_t sessionId)
	{
		count_player_++;
		return true;
	}

	bool OnGroupLeave(uint64_t sessionId)
	{
		count_player_--;
		return true;
	}

	void OnGroupUpdate()
	{
	}

	// TODO: ¼öÁ¤
	bool CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
	{

	
		return true;
	}

private:

	GroupServer* server_;
	std::atomic<int> count_player_ = 0;
};
