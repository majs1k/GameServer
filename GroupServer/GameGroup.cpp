#include "GameGroup.h"
#include "GroupServer.h"
#include "Utils/Profiler.h"


GameGroup::GameGroup(GroupServer* server)
{
	server_ = server;

	groupDispatcher_.stub_ = this;
}

bool GameGroup::OnGroupJoin(uint64_t sessionId)
{
	count_player_++;

	int64_t playerId;

	{
		std::lock_guard<std::mutex> lock(server_->hashmapLock_);

		auto it = server_->sessionIdToPlayerId_.find(sessionId);

		if (it == server_->sessionIdToPlayerId_.end())
			return false;

		playerId = it->second;
	}

	server_->proxy_.SC_GAME_RES_LOGIN(sessionId, 1, playerId);
	return true;
}

bool GameGroup::OnGroupLeave(uint64_t sessionId)
{
	count_player_--;
	return true;
}

void GameGroup::OnGroupUpdate()
{
}

bool GameGroup::CS_GAME_REQ_ECHO(uint64_t sessionId, int64_t playerId, int64_t sendTick)
{
	//PRO("echo");

	server_->proxy_.SC_GAME_RES_ECHO(sessionId, playerId, sendTick);
	return true;
}

bool GameGroup::CS_GAME_REQ_HEARTBEAT(uint64_t sessionId)
{
	return true;
}
