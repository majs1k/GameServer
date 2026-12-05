#pragma once
#include "RpcModule.h"


struct Player
{
	uint64_t sessionId_;
	int64_t playerId_;
	Email email_;
	Nickname nickname_;
	bool isInitSector_;
	// 0 ~ 49
	unsigned short sectorX_;
	unsigned short sectorY_;
	// 0 1 2 3
	//int mapId_;

	void Initialize(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname)
	{
		sessionId_ = sessionId;
		playerId_ = playerId;
		email_ = email;
		nickname_ = nickname;
		isInitSector_ = false;
	}
};
