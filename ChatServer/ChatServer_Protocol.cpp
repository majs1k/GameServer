#include "ChatServer.h"
#include "Utils/Logger.h"


void ChatServer::IN_REQ_REMOVE_PLAYER(uint64_t sessionId)
{
	Message* message = messagePool_.Alloc();
	message->Initialize(sessionId, nullptr, REMOVE_PLAYER);

	messageQueue_.Enqueue(message);
}

bool ChatServer::HANDLER_IN_REQ_REMOVE_PLAYER(uint64_t sessionId)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return false;

	Player* player = it->second;

	sessionIdToPlayer_.erase(sessionId);

	if (!player->isDisconnected_)
	{
		playerMap_.erase({ player->playerId_ });

		if (player->isInitSector_)
		{
			sector_[player->sectorY_][player->sectorX_].remove(player);
		}
	}

	// + 다른 플레이어들에게 퇴장 알림

	playerPool_.Free(player);
	return true;
}
