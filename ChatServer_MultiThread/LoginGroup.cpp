#include "ChatServer_Multi.h"
#include "LoginGroup.h"
#include "RpcModule.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"


LoginGroup::LoginGroup(ChatServer_Multi* server)
{
	server_ = server;

	rpc_.owner_ = server_;
	groupDispatcher_.stub_ = this;
}

void LoginGroup::OnGroupJoin(uint64_t sessionId)
{
	tps_update_++;
	count_join_++;
}

void LoginGroup::OnGroupLeave(uint64_t sessionId)
{
	tps_update_++;
	count_leave_++;

	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return;

	Player* player = it->second;

	sessionIdToPlayer_.erase(player->sessionId_);

	{
		std::lock_guard<std::mutex> lock(server_->tempLock_);

		server_->tempSessionIdToPlayerMap_[sessionId] = player;
	}

	LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "login group leave / session=%d / id=%d", player->sessionId_, player->playerId_);
}

void LoginGroup::OnGroupRelease(uint64_t sessionId)
{
	tps_update_++;
	count_release_++;

	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return;

	Player* player = it->second;

	sessionIdToPlayer_.erase(sessionId);

	server_->globalPlayerMap_.erase({ player->playerId_ });

	server_->playerPool_.Free(player);
}

void LoginGroup::OnGroupRecv(uint64_t sessionId, Packet* packet)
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

void LoginGroup::OnGroupFrame()
{
}

bool LoginGroup::CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it != sessionIdToPlayer_.end())
	{
		rpc_.SC_CHAT_RES_LOGIN(sessionId, dfLOGIN_STATUS_FAIL, playerId);
		return true;
	}

	// + 세션 키 인증

	auto it2 = server_->globalPlayerMap_.find(playerId);

	/// 중복 로그인 시 모두 종료
	if (it2 != server_->globalPlayerMap_.end())
	{
		Player* alreadyLoginedPlayer = it2->second;

		count_dupLogin_++;
		server_->Disconnect(alreadyLoginedPlayer->sessionId_);
		//LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "duplicate login / id=%d", playerId);

		return false;
	}

	Player* player = server_->playerPool_.Alloc();
	player->Initialize(sessionId, playerId, email, nickname);

	sessionIdToPlayer_.insert({ player->sessionId_ , player });
	server_->globalPlayerMap_.insert({ player->playerId_ , player });

	rpc_.SC_CHAT_RES_LOGIN(sessionId, dfLOGIN_STATUS_OK, playerId);
	return true;
}

bool LoginGroup::CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return false;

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

	player->isInitSector_ = true;
	player->sectorX_ = sectorX;
	player->sectorY_ = sectorY;

	MapGroup* targetMapGroup = server_->SectorToMapGroup(sectorX, sectorY);

	/// 새로운 그룹으로 이동
	server_->MoveGroup(sessionId, targetMapGroup);
	return true;
}

bool LoginGroup::CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId)
{
	return true;
}
