#include "ChatServer_Multi.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


ChatServer_Multi::ChatServer_Multi()
{
	proxy_.owner_ = this;
	rpcDispatcher_.stub_ = this;

	for (int i = 0; i < MAP_GROUP_MAX; i++)
	{
		MapGroup* group = new MapGroup(this);
		mapGroups_.push_back(group);

		RegisterGroup(group);
	}
}

ChatServer_Multi::~ChatServer_Multi()
{
}

bool ChatServer_Multi::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void ChatServer_Multi::OnAccept(uint64_t sessionId)
{
}

void ChatServer_Multi::OnRelease(uint64_t sessionId)
{
	tps_update_++;
	Player* player;

	{
		std::lock_guard<std::mutex> lock(hashmapLock_);

		auto it = sessionIdToPlayer_.find(sessionId);

		if (it == sessionIdToPlayer_.end())
			return;

		player = it->second;

		sessionIdToPlayer_.erase(sessionId);
		playerMap_.erase({ player->playerId_ });
	}

	// + 다른 플레이어들에게 퇴장 알림

	playerPool_.Free(player);
}

void ChatServer_Multi::OnRecv(uint64_t sessionId, Packet* packet)
{
	unsigned short type;
	*packet >> type;

	bool success;
	tps_update_++;

	success = rpcDispatcher_.DispatchPacket(sessionId, packet, type);

	if (!success)
	{
		Disconnect(sessionId);
	}
}

void ChatServer_Multi::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);
	int tps_update =
		tps_update_.exchange(0) +
		mapGroups_[0]->tps_update_.exchange(0) +
		mapGroups_[1]->tps_update_.exchange(0) +
		mapGroups_[2]->tps_update_.exchange(0) +
		mapGroups_[3]->tps_update_.exchange(0);

	int tps_CS_CHAT_REQ_LOGIN = tps_CS_CHAT_REQ_LOGIN_.exchange(0);

	int tps_CS_CHAT_REQ_SECTOR_MOVE =
		tps_CS_CHAT_REQ_SECTOR_MOVE_.exchange(0) +
		mapGroups_[0]->tps_CS_CHAT_REQ_SECTOR_MOVE_.exchange(0) +
		mapGroups_[1]->tps_CS_CHAT_REQ_SECTOR_MOVE_.exchange(0) +
		mapGroups_[2]->tps_CS_CHAT_REQ_SECTOR_MOVE_.exchange(0) +
		mapGroups_[3]->tps_CS_CHAT_REQ_SECTOR_MOVE_.exchange(0);

	int tps_CS_CHAT_REQ_CHAT =
		mapGroups_[0]->tps_CS_CHAT_REQ_CHAT_.exchange(0) +
		mapGroups_[1]->tps_CS_CHAT_REQ_CHAT_.exchange(0) +
		mapGroups_[2]->tps_CS_CHAT_REQ_CHAT_.exchange(0) +
		mapGroups_[3]->tps_CS_CHAT_REQ_CHAT_.exchange(0);

	printf("---------------------------\n");
	printf("         CHAT SERVER\n");
	printf("---------------------------\n");

	printf("%14s : %10d\n", "Session", sessionCount_.load());
	printf("%14s : %10d\n", "Player", static_cast<int>(playerMap_.size()));
	printf("%14s : %10d\n", "Accept", count_accept_.load());
	printf("%14s : %10d\n", "Discon", count_disconnect_.load());
	printf("%14s : %10d\n", "DupLogin", count_dupLogin_.load());
	printf("%14s : %10d\n", "Timeout", count_recv_timeout_.load());
	printf("%14s : %10d / %2d\n\n", "Worker", count_worker_.load(), workerMax_);

	printf("%14s : %10d\n", "Accept TPS", tps_accept);
	printf("%14s : %10d\n", "RecvM TPS", tps_recv);
	printf("%14s : %10d\n", "SendM TPS", tps_send);
	printf("%14s : %10d\n", "UpdateM TPS", tps_update);
	printf("%14s : %10d\n", "Login", tps_CS_CHAT_REQ_LOGIN);
	printf("%14s : %10d\n", "Move", tps_CS_CHAT_REQ_SECTOR_MOVE);
	printf("%14s : %10d\n\n", "Chat", tps_CS_CHAT_REQ_CHAT);

	printf("%14s : %10d\n", "Packet Pool", packetPool_.Capacity());
	printf("%14s : %10d\n\n", "Player Pool", playerPool_.Capacity());

	printf("%-10s | Player: %10d | Join: %10d | Leave: %10d\n",
		"Map_0",
		static_cast<int>(mapGroups_[0]->sessionIdToPlayer_.size()),
		mapGroups_[0]->count_join_.load(),
		mapGroups_[0]->count_leave_.load());

	printf("%-10s | Player: %10d | Join: %10d | Leave: %10d\n",
		"Map_1",
		static_cast<int>(mapGroups_[1]->sessionIdToPlayer_.size()),
		mapGroups_[1]->count_join_.load(),
		mapGroups_[1]->count_leave_.load());

	printf("%-10s | Player: %10d | Join: %10d | Leave: %10d\n",
		"Map_2",
		static_cast<int>(mapGroups_[2]->sessionIdToPlayer_.size()),
		mapGroups_[2]->count_join_.load(),
		mapGroups_[2]->count_leave_.load());

	printf("%-10s | Player: %10d | Join: %10d | Leave: %10d\n\n",
		"Map_3",
		static_cast<int>(mapGroups_[3]->sessionIdToPlayer_.size()),
		mapGroups_[3]->count_join_.load(),
		mapGroups_[3]->count_leave_.load());

	cpuUsage.UpdateCpuTime();
	monitor.Update();

	printf("%14s : %10.2f %% / U %10.2f %% / K %10.2f %%\n",
		"Process CPU", cpuUsage.ProcessTotal(),
		cpuUsage.ProcessUser(), cpuUsage.ProcessKernel());

	printf("%14s : %10.2f MB\n",
		"Private Mem", monitor.PrivateMemoryMB());

	printf("%14s : %10.2f KB/s\n", "Network Recv", monitor.NetworkRecvKB());
	printf("%14s : %10.2f KB/s\n\n", "Network Send", monitor.NetworkSendKB());
}

MapGroup* ChatServer_Multi::SectorToMapGroup(unsigned short x, unsigned short y)
{
	if (0 <= x && x < 25 && 0 <= y && y < 25)
	{
		return  mapGroups_[0];
	}
	else if (25 <= x && x < 50 && 0 <= y && y < 25)
	{
		return mapGroups_[1];
	}
	else if (0 <= x && x < 25 && 25 <= y && y < 50)
	{
		return mapGroups_[2];
	}
	else if (25 <= x && x < 50 && 25 <= y && y < 50)
	{
		return mapGroups_[3];
	}
	else
	{
		return nullptr;
	}
}
