#include "ChatServer.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


bool ChatServer::CS_CHAT_REQ_LOGIN(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
	//std::string token;

	//bool ret = redis_.Get("token:" + std::to_string(playerId), token);

	//if (ret == false)
	//{
	//	//__debugbreak();

	//	Disconnect(sessionId);

	//	LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "sessionkey get nothing / id=0x%016llx", sessionId);
	//}

	///// token에 널문자가 없기 때문에 문자열이 아닌 메모리 자체를 비교해야함
	//if (memcmp(sessionKey.sessionKey_, token.c_str(), sizeof(SessionKey)) != 0)
	//{
	//	// TODO: 삭제
	//	//__debugbreak();

	//	Disconnect(sessionId);

	//	LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "sessionkey wrong / id=0x%016llx", sessionId);
	//}

	//redis_.Del("token:" + std::to_string(playerId));


	/// 세션 관련 (주석 유지)
	//int64_t ret = redis_.Incr("session:" + std::to_string(playerId));

	//if (ret != 2)
	//{
	//	__debugbreak();

	//	Disconnect(sessionId);

	//	/// + 게임 서버로 알림
	//}


	/// HACK: 로그인 연동 버전
	std::lock_guard<std::recursive_mutex> lock(contentsLock_);


	auto it = sessionIdToPlayer_.find(sessionId);

	if (it != sessionIdToPlayer_.end())
	{
		proxy_.SC_CHAT_RES_LOGIN(sessionId, dfLOGIN_STATUS_FAIL, playerId);

		LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "login session error / id=0x%016llx", sessionId);

		return true;
	}

	auto it2 = playerMap_.find(playerId);

	// 중복 접속 시 기존 접속만 종료
	// 어택 x 더미를 로컬에서 같이 테스트시 발생 불가 (RST 유실 발생 안함)
	if (it2 != playerMap_.end())
	{
		Player* alreadyLoginedPlayer = it2->second;

		alreadyLoginedPlayer->isDisconnected_ = true;

		/// 더미가 기존 로그인만 끊는 구조라 반드시 여기서 다 삭제
		playerMap_.erase({ alreadyLoginedPlayer->playerId_ });

		if (alreadyLoginedPlayer->isInitSector_)
		{
			sector_[alreadyLoginedPlayer->sectorY_][alreadyLoginedPlayer->sectorX_].remove(alreadyLoginedPlayer);
		}

		count_dupLogin_++;
		Disconnect(alreadyLoginedPlayer->sessionId_);

		LOG("CHATSERVER", ELOG::SYSTEM_LEVEL, "duplicate login / id=0x%016llx / playerId=%d", sessionId, playerId);
	}

	Player* player = playerPool_.Alloc();
	player->Initialize(sessionId, playerId, email, nickname);

	sessionIdToPlayer_.insert({ player->sessionId_ , player });
	playerMap_.insert({ playerId, player });

	proxy_.SC_CHAT_RES_LOGIN(sessionId, dfLOGIN_STATUS_OK, playerId);
	return true;
}

bool ChatServer::CS_CHAT_REQ_SECTOR_MOVE(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
	/// HACK: 로그인 연동 버전
	std::lock_guard<std::recursive_mutex> lock(contentsLock_);


	auto it = sessionIdToPlayer_.find(sessionId);

	if (it == sessionIdToPlayer_.end())
		return false;

	Player* player = it->second;

	if (playerId != player->playerId_)
	{
		//__debugbreak();
		//LOG("CHATSERVER", ELOG::ERROR_LEVEL, "req_sectormove id error / id: %d", playerId);
		return false;
	}

	if (sectorX < 0 || sectorX >= SECTOR_WIDTH || sectorY < 0 || sectorY >= SECTOR_HEIGHT)
	{
		//LOG("CHATSERVER", ELOG::ERROR_LEVEL, "not valid sector / id=%d / sectorX=%d / secotrY=%d", player->playerId_, sectorX, sectorY);
		return false;
	}

	if (!player->isInitSector_)
	{
		player->isInitSector_ = true;
	}
	else
	{
		// 만약 1칸씩만 이동이 가능하다면 추가
		//if (abs(sectorX - player->sectorX_) > 1 || abs(sectorY - player->sectorY_) > 1)
		//{
		//	return false;
		//}

		sector_[player->sectorY_][player->sectorX_].remove(player);
	}

	player->sectorX_ = sectorX;
	player->sectorY_ = sectorY;

	sector_[player->sectorY_][player->sectorX_].push_back(player);

	proxy_.SC_CHAT_RES_SECTOR_MOVE(sessionId, player->playerId_, player->sectorX_, player->sectorY_);
	return true;
}

bool ChatServer::CS_CHAT_REQ_CHAT(uint64_t sessionId, int64_t playerId, Chat& chat)
{
	/// HACK: 로그인 연동 버전
	std::lock_guard<std::recursive_mutex> lock(contentsLock_);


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
	sessionIds.reserve(1000);

	for (int i = 0; i < 3; i++)
	{
		for (int j = 0; j < 3; j++)
		{
			unsigned short sectorNX = player->sectorX_ + dx[i];
			unsigned short sectorNY = player->sectorY_ + dy[j];

			if (sectorNX < 0 || sectorNX >= SECTOR_WIDTH || sectorNY < 0 || sectorNY >= SECTOR_HEIGHT)
				continue;

			for (auto& target : sector_[sectorNY][sectorNX])
			{
				//g_Proxy.ResMessage(target->sessionId_, player->playerId_, player->email_, player->nickname_, chat);
				sessionIds.push_back(target->sessionId_);
			}
		}
	}

	/// packet 재활용
	proxy_.SC_CHAT_RES_CHAT(sessionIds, player->playerId_, player->email_, player->nickname_, chat);

	/// 디버깅
	//if (chat.chat_[0] == L'=')
	//{
	//	std::lock_guard<std::mutex> lock(debuggingLock_);
	//	debuggingMap_[sessionId] = 1;
	//}

	return true;
}

bool ChatServer::CS_CHAT_REQ_HEARTBEAT(uint64_t sessionId)
{
	// 세션에서 타임아웃 체크하므로 아무것도 할거 없음
	return true;
}
