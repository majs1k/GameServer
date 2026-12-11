#pragma once
#include <vector>
#include <list>
#include <mutex>
#include <atomic>
#include "../Utils/TickController.h"
#include "../Rpc/RpcDispatcher.h"
#include "../Network/NetServer.h"

//class Packet;


class Group
{
	friend class NetServer;

public:

	virtual ~Group() = default;

	virtual bool OnGroupJoin(uint64_t sessionId) = 0;
	virtual bool OnGroupLeave(uint64_t sessionId) = 0;
	virtual void OnGroupUpdate() = 0;

	int Fps()
	{
		return tickController_.Fps();
	}

	std::atomic<int> tps_update_ = 0;
	std::atomic<int> count_join_ = 0;
	std::atomic<int> count_leave_ = 0;
	std::atomic<int> count_release_ = 0;

	TickController tickController_{ 1 };
	RpcDispatcher groupDispatcher_;

	//std::mutex mutex_;
	//std::condition_variable cv_;

	//void Notify()
	//{
	//	std::lock_guard<std::mutex> lock(mutex_);
	//	cv_.notify_one();
	//}

	//void Wait()
	//{
	//	std::unique_lock<std::mutex> lock(mutex_);
	//	cv_.wait(lock);
	//}
};
