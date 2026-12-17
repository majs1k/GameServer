#pragma once
#include <vector>
#include <list>
#include <thread>
#include <mutex>
#include <atomic>
#include "../Rpc/RpcDispatcher.h"

#include "../Utils/TickController.h"

#include <WinSock2.h>


class Group
{
	friend class NetServer;

public:

	virtual ~Group()
	{
		//if (groupThreads_[i].joinable())
		//{
		//	groupThreads_[i].join();
		//}
	}

	virtual bool OnGroupJoin(uint64_t sessionId) = 0;
	virtual bool OnGroupLeave(uint64_t sessionId) = 0;
	virtual void OnGroupUpdate() = 0;

	int Fps() const
	{
		return tickController_.Fps();
	}

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_join_ = 0;
	std::atomic<int> count_leave_ = 0;

	constexpr static int GROUP_THREAD_MAX = 2;

	//std::thread groupThread_;
	std::thread groupThreads_[GROUP_THREAD_MAX];
	std::thread groupUpdateThread_;

	RpcDispatcher groupDispatcher_;
	TickController tickController_{ 20 };

	HANDLE messageEvents_[GROUP_THREAD_MAX];
	HANDLE updateEvents_[GROUP_THREAD_MAX];
};
