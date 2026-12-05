#pragma once
#include "Utils/Group.h"
#include "Player.h"

class ChatServer_Multi;


class LoginGroup : public Group
{
	friend class ChatServer_Multi;

public:

	LoginGroup(ChatServer_Multi* server);

	virtual void OnGroupJoin(uint64_t sessionId);
	virtual void OnGroupLeave(uint64_t sessionId);
	virtual void OnGroupRelease(uint64_t sessionId);
	virtual bool OnGroupRecv(uint64_t sessionId, Packet* packet, unsigned short type);
	virtual void OnGroupFrame();

	bool CS_ReqEnterServer(uint64_t sessionId, int64_t playerId, Email& email, Nickname& nickname, SessionKey& sessionKey);
	bool CS_ReqSectorMove(uint64_t sessionId, int64_t playerId, ushort sectorX, ushort sectorY);
	bool CS_ReqHeartbeat(uint64_t sessionId);

private:

	constexpr static int SECTOR_WIDTH = 50;
	constexpr static int SECTOR_HEIGHT = 50;
	constexpr static int dx[3] = { 0, 1, -1 };
	constexpr static int dy[3] = { 0, 1, -1 };

	ChatServer_Multi* server_;

	std::unordered_map<uint64_t, Player*> sessionIdToPlayer_;
	//std::unordered_map<int64_t, Player*> playerMap_;

	std::atomic<int> tps_contents_ = 0;
	std::atomic<int> count_join_ = 0;
	std::atomic<int> count_leave_ = 0;
	std::atomic<int> count_release_ = 0;
	std::atomic<int> count_dupLogin_ = 0;
};
