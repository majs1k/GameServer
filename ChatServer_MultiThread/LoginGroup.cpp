#include "ChatServer_Multi.h"
#include "LoginGroup.h"
#include "RpcModule.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"


LoginGroup::LoginGroup(ChatServer_Multi* server)
{
	server_ = server;
}

void LoginGroup::OnGroupJoin(uint64_t sessionId)
{
	tps_contents_++;
	count_join_++;
}

void LoginGroup::OnGroupLeave(uint64_t sessionId)
{
	tps_contents_++;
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
	tps_contents_++;
	count_release_++;

	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return;

	Player* player = it->second;

	sessionIdToPlayer_.erase(sessionId);

	server_->playerPool_.Free(player);
}

bool LoginGroup::OnGroupRecv(uint64_t sessionId, Packet* packet, unsigned short type)
{
	tps_contents_++;
	
	switch (type)
	{
	case 1:
	{
		int64_t playerId;
		Email email;
		Nickname nickname;
		SessionKey sessionKey;

		*packet >> playerId >> email >> nickname >> sessionKey;

		if (packet->IsError())
			return false;

		return CS_ReqEnterServer(sessionId, playerId, email, nickname, sessionKey);
	}
	case 3:
	{
		int64_t playerId;
		ushort sectorX;
		ushort sectorY;

		*packet >> playerId >> sectorX >> sectorY;

		if (packet->IsError())
			return false;

		return CS_ReqSectorMove(sessionId, playerId, sectorX, sectorY);
	}
	case 7:
	{
		*packet;

		if (packet->IsError())
			return false;

		return CS_ReqHeartbeat(sessionId);
	}
	default:
	{
		return false;
	}
	}
}

void LoginGroup::OnGroupFrame()
{
}

bool LoginGroup::CS_ReqEnterServer(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
	auto it = sessionIdToPlayer_.find(sessionId);

	if (it != sessionIdToPlayer_.end())
	{
		g_Proxy.SC_ResEnterServer(sessionId, ELOGIN::FAIL, playerId);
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
	}

	Player* player = server_->playerPool_.Alloc();
	player->Initialize(sessionId, playerId, email, nickname);

	sessionIdToPlayer_.insert({ player->sessionId_ , player });
	server_->globalPlayerMap_.insert({ player->playerId_ , player });

	g_Proxy.SC_ResEnterServer(sessionId, ELOGIN::SUCCESS, playerId);
	return true;
}

bool LoginGroup::CS_ReqSectorMove(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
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

bool LoginGroup::CS_ReqHeartbeat(uint64_t sessionId)
{
	return true;
}
