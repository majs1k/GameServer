#include "ChatServer_Multi.h"
#include "RpcModule.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"


bool ChatServer_Multi::CS_ReqEnterServer(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey)
{
	{
		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it != sessionIdToPlayer_.end())
		{
			proxy_.SC_ResEnterServer(sessionId, ELOGIN::FAIL, playerId);
			return true;
		}
	}

	std::lock_guard<std::recursive_mutex> lock(mapLock_[INITIAL_MAP_ID]);

	Player* alreadyLoginedPlayer = nullptr;

	{
		std::lock_guard<std::mutex> lock(playerMapLock_);

		auto it = playerMap_.find(playerId);

		// 중복 접속 시 기존 접속만 종료
		// 어택 x 더미를 로컬에서 같이 테스트시 발생 불가 (RST 유실 발생 안함)
		if (it != playerMap_.end())
		{
			alreadyLoginedPlayer = it->second;

			// 반드시 여기서 삭제
			playerMap_.erase({ alreadyLoginedPlayer->playerId_ });
		}
	}

	/// TODO: 다른 맵의 자원에 접근함... 수정
	if (alreadyLoginedPlayer != nullptr)
	{
		if (alreadyLoginedPlayer->isInitSector_)
		{
			{
				std::lock_guard<std::recursive_mutex> lock(mapLock_[alreadyLoginedPlayer->mapId_]);
				
				sector_[alreadyLoginedPlayer->mapId_][alreadyLoginedPlayer->sectorY_][alreadyLoginedPlayer->sectorX_].remove(alreadyLoginedPlayer);
			}
		}

		count_dupLogin_++;
		Disconnect(alreadyLoginedPlayer->sessionId_);
	}

	// + 세션 키 인증

	Player* player = playerPool_.Alloc();
	player->Initialize(sessionId, playerId, email, nickname);

	{
		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

		sessionIdToPlayer_.insert({ player->sessionId_ , player });
	}

	{
		std::lock_guard<std::mutex> lock(playerMapLock_);

		playerMap_.insert({ playerId, player });
	}

	playerCount_++;

	proxy_.SC_ResEnterServer(sessionId, ELOGIN::SUCCESS, playerId);
	return true;
}

bool ChatServer_Multi::CS_ReqSectorMove(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY)
{
	Player* player;

	{
		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it == sessionIdToPlayer_.end())
			return false;

		player = it->second;
	}

	int targetMapId;

	{
		std::lock_guard<std::recursive_mutex> lock(mapLock_[player->mapId_]);


		if (!player->isLogin_)
			return false;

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

		targetMapId = SectorToMapId(sectorX, sectorY);

		if (player->isInitSector_)
		{
			/// 섹터 제거
			sector_[player->mapId_][player->sectorY_][player->sectorX_].remove(player);
		}
		else
		{
			player->isInitSector_ = true;
		}

		if (targetMapId == player->mapId_)
		{
			player->sectorX_ = sectorX;
			player->sectorY_ = sectorY;

			/// 섹터 삽입
			sector_[player->mapId_][player->sectorY_][player->sectorX_].push_back(player);

			proxy_.SC_ResSectorMove(sessionId, player->playerId_, player->sectorX_, player->sectorY_);
			return true;
		}
	}
	
	//Message* message = messagePool_.Alloc();
	//CreatePkt_SS_ReqSectorMove(message, sessionId, playerId, sectorX, sectorY);
	
	//messageQueue_[mapId].Enqueue(message);

	std::lock_guard<std::recursive_mutex> lock(mapLock_[targetMapId]);

	player->sectorX_ = sectorX;
	player->sectorY_ = sectorY;
	player->mapId_ = targetMapId;

	/// 섹터 삽입
	sector_[player->mapId_][player->sectorY_][player->sectorX_].push_back(player);

	proxy_.SC_ResSectorMove(sessionId, player->playerId_, player->sectorX_, player->sectorY_);
	return true;
}

/// 다른 맵으로는 전달 안함.
bool ChatServer_Multi::CS_ReqChat(uint64_t sessionId, int64_t playerId, Chat& chat)
{
	Player* player;

	{
		std::lock_guard<std::mutex> lock(sessionIdToPlayerLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it == sessionIdToPlayer_.end())
			return false;

		player = it->second;
	}

	std::lock_guard<std::recursive_mutex> lock(mapLock_[player->mapId_]);


	if (!player->isLogin_)
		return false;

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

			int targetMapId = SectorToMapId(sectorNX, sectorNY);

			if (targetMapId == player->mapId_)
			{
				for (auto& target : sector_[player->mapId_][sectorNY][sectorNX])
				{
					//if (target->isLogin_)
					{
						//proxy_.ResMessage(target->sessionId_, player->playerId_, player->email_, player->nickname_, chat);
						sessionIds.push_back(target->sessionId_);
					}
				}
			}
		}
	}

	/// packet 재활용
	proxy_.SC_ResChat(sessionIds, player->playerId_, player->email_, player->nickname_, chat);
	return true;
}

bool ChatServer_Multi::CS_ReqHeartbeat(uint64_t sessionId)
{
	// 세션에서 타임아웃 체크하므로 아무것도 할거 없음
	return true;
}
