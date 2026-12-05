#pragma once
#include <mutex>

class Packet;


class Group
{
public:

	virtual ~Group() = default;

	virtual void OnGroupJoin(uint64_t sessionId) = 0;
	virtual void OnGroupLeave(uint64_t sessionId) = 0;

	virtual void OnGroupRelease(uint64_t sessionId) = 0;
	virtual bool OnGroupRecv(uint64_t sessionId, Packet* packet, unsigned short type) = 0;

	virtual void OnGroupFrame() = 0;

	void Lock()
	{
		groupLock_.lock();
	}

	void Unlock()
	{
		groupLock_.unlock();
	}

private:

	std::recursive_mutex groupLock_;
};
