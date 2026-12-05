#include "ChatServer.h"
#include "Utils/Logger.h"


void ChatServer::RemovePlayer(uint64_t sessionId)
{
	Message* message = messagePool_.Alloc();
	message->Initialize(sessionId, nullptr, IN_REMOVE_PLAYER);

	messageQueue_.Enqueue(message);
}

bool ChatServer::IN_RemovePlayer(uint64_t sessionId)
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

//void ChatServer_Group::RemovePlayer(uint64_t sessionId)
//{
//	tps_contents_++;
//	tps_IN_RemovePlayer_++;
//
//
//	auto it = sessionIdToPlayer_.find(sessionId);
//
//	if (it == sessionIdToPlayer_.end())
//		return;
//
//	Player* player = it->second;
//
//	sessionIdToPlayer_.erase(sessionId);
//	playerMap_.erase({ player->playerId_ });
//
//	if (player->isInitSector_)
//	{
//		sector_[player->sectorY_][player->sectorX_].remove(player);
//	}
//
//	// + 다른 플레이어들에게 퇴장 알림
//
//	playerPool_.Free(player);
//}
