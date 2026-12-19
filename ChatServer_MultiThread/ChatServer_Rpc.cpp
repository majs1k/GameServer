#include "ChatServer_Multi.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


bool ChatServer_Multi::CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
	{
		std::lock_guard<std::mutex> lock(hashmapLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it != sessionIdToPlayer_.end())
		{
			proxy_.SC_CHAT_RES_LOGIN(sessionId, dfLOGIN_STATUS_FAIL, playerId);
			return true;
		}

		// + 세션 키 인증

		auto it2 = playerMap_.find(playerId);

		/// 중복 로그인 시 모두 종료
		if (it2 != playerMap_.end())
		{
			Player* alreadyLoginedPlayer = it2->second;

			count_dupLogin_++;
			Disconnect(alreadyLoginedPlayer->sessionId_);
			//LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "duplicate login / id=%d", playerId);

			return false;
		}

		Player* player = playerPool_.Alloc();
		player->Initialize(sessionId, playerId, email, nickname);

		sessionIdToPlayer_.insert({ player->sessionId_ , player });
		playerMap_.insert({ player->playerId_ , player });
	}

	proxy_.SC_CHAT_RES_LOGIN(sessionId, dfLOGIN_STATUS_OK, playerId);
	return true;
}

bool ChatServer_Multi::CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
	Player* player;

	{
		std::lock_guard<std::mutex> lock(hashmapLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it == sessionIdToPlayer_.end())
			return false;

		player = it->second;
	}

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

	MapGroup* targetMapGroup = SectorToMapGroup(sectorX, sectorY);

	/// 새로운 그룹으로 이동
	MoveGroup(sessionId, targetMapGroup);
	return true;
}

bool ChatServer_Multi::CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId)
{
	return true;
}
