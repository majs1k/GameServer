#include "ChatServer_Multi.h"
#include "MapGroup.h"
#include "RpcModule.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"


MapGroup::MapGroup(ChatServer_Multi* server)
{
	server_ = server;

	rpc_.owner_ = server_;
	groupDispatcher_.stub_ = this;
}

void MapGroup::OnGroupJoin(uint64_t sessionId)
{
	tps_update_++;
	count_join_++;

	Player* player;

	{
		std::lock_guard<std::mutex> lock(server_->tempLock_);

		auto it = server_->tempSessionIdToPlayerMap_.find(sessionId);

		if (it == server_->tempSessionIdToPlayerMap_.end())
			return;

		player = it->second;

		server_->tempSessionIdToPlayerMap_.erase(sessionId);
	}

	sessionIdToPlayer_.insert({ player->sessionId_ , player });
	playerMap_.insert({ player->playerId_, player });

	sector_[player->sectorY_][player->sectorX_].push_back(player);

	rpc_.SC_CHAT_RES_SECTOR_MOVE(sessionId, player->playerId_, player->sectorX_, player->sectorY_);

	LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "chat group join / session=%d / id=%d", player->sessionId_, player->playerId_);
}

void MapGroup::OnGroupLeave(uint64_t sessionId)
{
	tps_update_++;
	count_leave_++;

	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return;

	Player* player = it->second;

	sessionIdToPlayer_.erase(player->sessionId_);
	playerMap_.erase(player->playerId_);

	{
		std::lock_guard<std::mutex> lock(server_->tempLock_);

		server_->tempSessionIdToPlayerMap_[sessionId] = player;
	}

	LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "chat group leave / session=%d / id=%d", player->sessionId_, player->playerId_);
}

void MapGroup::OnGroupRelease(uint64_t sessionId)
{
	tps_update_++;
	count_release_++;

	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return;

	Player* player = it->second;

	sessionIdToPlayer_.erase(sessionId);
	playerMap_.erase({ player->playerId_ });
	sector_[player->sectorY_][player->sectorX_].remove(player);

	server_->globalPlayerMap_.erase({ player->playerId_ });

	// + 다른 플레이어들에게 퇴장 알림

	server_->playerPool_.Free(player);

	LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "chat group release / session=%d / id=%d", player->sessionId_, player->playerId_);
}

void MapGroup::OnGroupRecv(uint64_t sessionId, Packet* packet)
{
	unsigned short type;
	*packet >> type;

	bool success;
	tps_update_++;

	success = groupDispatcher_.DispatchPacket(sessionId, packet, type);

	if (!success)
	{
		server_->Disconnect(sessionId);
	}
}

void MapGroup::OnGroupFrame()
{
}

bool MapGroup::CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
	{
		return false;
	}

	Player* player = it->second;

	if (playerId != player->playerId_)
	{
		//__debugbreak();
		//LOG("CHATSERVER", ELOG::ERROR_LEVEL, "req_sectormove id error / id=%d", playerId);
		return false;
	}

	if (sectorX < 0 || sectorX >= SECTOR_WIDTH || sectorY < 0 || sectorY >= SECTOR_HEIGHT)
	{
		//LOG("CHATSERVER", ELOG::ERROR_LEVEL, "not valid sector / id=%d / sectorX=%d / secotrY=%d", player->playerId_, sectorX, sectorY);
		return false;
	}

	MapGroup* targetMapGroup = server_->SectorToMapGroup(sectorX, sectorY);

	sector_[player->sectorY_][player->sectorX_].remove(player);

	player->sectorX_ = sectorX;
	player->sectorY_ = sectorY;

	if (targetMapGroup == this)
	{
		sector_[player->sectorY_][player->sectorX_].push_back(player);

		rpc_.SC_CHAT_RES_SECTOR_MOVE(sessionId, player->playerId_, player->sectorX_, player->sectorY_);
		return true;
	}

	/// 새로운 그룹으로 이동
	server_->MoveGroup(sessionId, targetMapGroup);
	return true;
}

bool MapGroup::CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return false;

	Player* player = it->second;

	if (!player->isInitSector_)
	{
		//LOG("CHATSERVER", ELOG::ERROR_LEVEL, "not init sector / id=%d", player->playerId_);
		return false;
	}

	if (playerId != player->playerId_)
	{
		//__debugbreak();
		//LOG("CHATSERVER", ELOG::ERROR_LEVEL, "req_chat id error / id=%d", playerId);
		return false;
	}

	std::vector<uint64_t> sessionIds;

	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			unsigned short sectorNX = player->sectorX_ + dx[i];
			unsigned short sectorNY = player->sectorY_ + dy[j];

			if (sectorNX < 0 || sectorNX >= SECTOR_WIDTH || sectorNY < 0 || sectorNY >= SECTOR_HEIGHT)
				continue;

			MapGroup* targetMapGroup = server_->SectorToMapGroup(sectorNX, sectorNY);

			// 같은 맵으로만 전달
			if (targetMapGroup == this)
			{
				for (auto& target : sector_[sectorNY][sectorNX])
				{
					//g_Proxy.ResMessage(target->sessionId_, player->playerId_, player->email_, player->nickname_, chat);
					sessionIds.push_back(target->sessionId_);
				}
			}
		}
	}

	/// packet 재활용
	rpc_.SC_CHAT_RES_CHAT(sessionIds, player->playerId_, player->email_, player->nickname_, chat);
	return true;
}

bool MapGroup::CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId)
{
	return true;
}
