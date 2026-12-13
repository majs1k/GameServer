#include "AuthGroup.h"
#include "GroupServer.h"


AuthGroup::AuthGroup(GroupServer* server)
{
	server_ = server;

	groupDispatcher_.stub_ = this;
}

bool AuthGroup::OnGroupJoin(uint64_t sessionId)
{
	count_player_++;
	return true;
}

bool AuthGroup::OnGroupLeave(uint64_t sessionId)
{
	count_player_--;
	return true;
}

void AuthGroup::OnGroupUpdate()
{
}

bool AuthGroup::CS_GAME_REQ_LOGIN(uint64_t sessionId, int64_t playerId, SessionKey& sessionKey, int version)
{
	{
		std::lock_guard<std::mutex> lock(server_->hashmapLock_);

		server_->sessionIdToPlayerId_.insert({ sessionId, playerId });
	}

	server_->MoveGroup(sessionId, server_->gameGroups_[playerId % server_->GROUP_MAX]);
	return true;
}
