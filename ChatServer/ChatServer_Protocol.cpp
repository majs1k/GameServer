#include "ChatServer.h"
#include "Utils/Logger.h"

//virtual bool OnRecvPacket(uint64_t sessionId, Packet* packet, ushort protocol)
//{
//	switch (protocol)
//	{
//	case IN_CREATE_PLAYER:

//		tps_SS_CreatePlayer_++;
//		return IN_CreatePlayer(sessionId);
//		break;

//	case IN_REMOVE_PLAYER:

//		tps_SS_RemovePlayer_++;
//		return IN_RemovePlayer(sessionId);
//		break;

//	default:

//		__debugbreak();
//	}
//}

//void ChatServer::CreatePlayer(uint64_t sessionId)
//{
//	//Message* message = messagePool_.Alloc();
//	//message->Initialize(sessionId, nullptr, IN_CREATE_PLAYER);
//
//	//messageQueue_.Enqueue(message);
//
//	tps_contents_++;
//	tps_IN_CreatePlayer_++;
//
//	std::lock_guard<std::recursive_mutex> lock(contentsLock_);
//
//	IN_CreatePlayer(sessionId);
//}
//
//bool ChatServer::IN_CreatePlayer(uint64_t sessionId)
//{
//	Player* player = playerPool_.Alloc();
//	player->Initialize(sessionId);
//
//	sessionIdToPlayer_.insert({ player->sessionId_ , player });
//	return true;
//}

void ChatServer::RemovePlayer(uint64_t sessionId)
{
	//Message* message = messagePool_.Alloc();
	//message->Initialize(sessionId, nullptr, IN_REMOVE_PLAYER);

	//messageQueue_.Enqueue(message);

	tps_contents_++;
	tps_IN_RemovePlayer_++;

	std::lock_guard<std::recursive_mutex> lock(contentsLock_);

	IN_RemovePlayer(sessionId);
}

bool ChatServer::IN_RemovePlayer(uint64_t sessionId)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return false;

	Player* player = it->second;

	sessionIdToPlayer_.erase(sessionId);

	if (player->isLogin_)
	{
		playerCount_--;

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
