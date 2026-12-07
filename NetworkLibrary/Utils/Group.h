#pragma once
#include <mutex>
#include <atomic>
#include "../Rpc/RpcDispatcher.h"

class Packet;


class Group
{
public:

	virtual ~Group() = default;

	virtual void OnGroupJoin(uint64_t sessionId) = 0;
	virtual void OnGroupLeave(uint64_t sessionId) = 0;
	virtual void OnGroupRelease(uint64_t sessionId) = 0;
	virtual void OnGroupRecv(uint64_t sessionId, Packet* packet) = 0;
	virtual void OnGroupFrame() = 0;

	void Lock()
	{
		groupLock_.lock();
	}

	void Unlock()
	{
		groupLock_.unlock();
	}

	bool CanFrameWork()
	{
		bool expected = false;

		// 반환값은 CAS 성공 여부임. Interlocked 방식과 다른점이므로 주의
		return frameWorkPending_.compare_exchange_strong(expected, true);
	}

	void CompleteFrameWork()
	{
		frameWorkPending_ = false;
	}

protected:
	
	RpcDispatcher groupDispatcher_;

private:

	std::recursive_mutex groupLock_;
	std::atomic<bool> frameWorkPending_ = false;
};
