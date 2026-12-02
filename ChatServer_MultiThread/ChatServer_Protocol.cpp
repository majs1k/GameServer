#include "ChatServer_Multi.h"
#include "RpcModule.h"


//void ChatServer_Multi::CreatePlayer(uint64_t sessionId)
//{
//	//Message* message = messagePool_.Alloc();
//	//message->Initialize(sessionId, nullptr, IN_CREATE_PLAYER);
//
//	//messageQueue_[INITIAL_MAP_ID].Enqueue(message);
//
//	std::lock_guard<std::recursive_mutex> lock(mapLock_[INITIAL_MAP_ID]);
//
//	tps_contents_++;
//	tps_IN_CreatePlayer_++;
//	IN_CreatePlayer(sessionId);
//}
//
//bool ChatServer_Multi::IN_CreatePlayer(uint64_t sessionId)
//{
//	Player* player = playerPool_.Alloc();
//
//	player->Initialize(sessionId);
//
//	{
//		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);
//
//		sessionIdToPlayer_.insert({ player->sessionId_ , player });
//	}
//
//	return true;
//}

void ChatServer_Multi::RemovePlayer(uint64_t sessionId)
{
	Player* player;

	{
		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it == sessionIdToPlayer_.end())
			return;

		player = it->second;
	}

	//Message* message = messagePool_.Alloc();
	//message->Initialize(sessionId, nullptr, IN_REMOVE_PLAYER);

	//messageQueue_[player->mapId_].Enqueue(message);

	std::lock_guard<std::recursive_mutex> lock(mapLock_[player->mapId_]);

	tps_contents_++;
	tps_IN_RemovePlayer_++;
	IN_RemovePlayer(sessionId);
}

bool ChatServer_Multi::IN_RemovePlayer(uint64_t sessionId)
{
	Player* player;

	{
		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it == sessionIdToPlayer_.end())
			return false;

		player = it->second;

		sessionIdToPlayer_.erase(sessionId);
	}

	{
		std::lock_guard<std::mutex> lock(playerMapLock_);

		playerMap_.erase({ player->playerId_ });
	}

	if (player->isLogin_)
	{
		playerCount_--;

		if (player->isInitSector_)
		{
			sector_[player->mapId_][player->sectorY_][player->sectorX_].remove(player);
		}
	}

	// + 다른 플레이어들에게 퇴장 알림

	playerPool_.Free(player);
	return true;
}

//void ChatServer_Multi::CreatePkt_SS_ReqSectorMove(Message* message, uint64_t sessionId, int64_t playerId, unsigned short sectorX, unsigned short sectorY)
//{
//	Packet* packet = packetPool_.Alloc();
//	packet->Initialize();
//
//	Pkt_SectorMove* buffer = reinterpret_cast<Pkt_SectorMove*>(packet->GetBodyPtr());
//
//	buffer->playerId_ = playerId;
//	buffer->sectorX_ = sectorX;
//	buffer->sectorY_ = sectorY;
//
//	message->Initialize(sessionId, packet, IN_SECTOR_MOVE);
//}
//
//bool ChatServer_Multi::IN_ReqSectorMove(uint64_t sessionId, Packet* packet)
//{
//	Pkt_SectorMove* pkt = reinterpret_cast<Pkt_SectorMove*>(packet->GetBodyPtr());
//
//	int64_t playerId = pkt->playerId_;
//	ushort sectorX = pkt->sectorX_;
//	ushort sectorY = pkt->sectorY_;
//	Player* player;
//
//}
