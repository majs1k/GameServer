#include "NetServer_Lock.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include "../Utils/TickController.h"
#include <Windows.h>


bool NetServer_Lock::Disconnect(uint64_t sessionId)
{
	Session* session;

	{
		std::lock_guard<std::recursive_mutex> lock(sessionMapLock_);

		auto it = sessionMap_.find(sessionId);

		if (it == sessionMap_.end())
			return false;

		session = it->second;

		session->sessionLock_.lock();
	}

	count_disconnect_++;

	if (session->disconnectFlag_ == false)
	{
		//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "Disconnect() / id=0x%016llx / iocount=%d", sessionId, session->ioCount_);
		
		/// 무조건 한번만 호출해야함. 소켓 재사용 가능
		session->disconnectFlag_ = true;

		closesocket(session->socket_);
	}

	session->sessionLock_.unlock();
	return true;
}

bool NetServer_Lock::SendPacket(uint64_t sessionId, Packet* packet)
{
	if (packet == nullptr)
		__debugbreak();

	Session* session;

	{
		std::lock_guard<std::recursive_mutex> lock(sessionMapLock_);

		auto it = sessionMap_.find(sessionId);

		if (it == sessionMap_.end())
			return false;

		session = it->second;

		session->sessionLock_.lock();
	}

	if (!packet->IsEncoding())
	{
		// HACK: 헤더 변경시 수정
		packet->SetNetHeader();
		packet->Encoding();
	}

	if (session->sendQueue_.size() >= NETSERVERLOCK_SEND_SIZE)
	{
		session->sessionLock_.unlock();

		Disconnect(sessionId);

		return false;
	}

	/// char* 링버퍼
	//session->sendQueue_.Enqueue(packet->GetBufferPtr(), packet->TotalUseSize());
	//delete packet;

	/// Packet* 큐
	packet->AddRef();

	//PRO_BEGIN("enq");
	session->sendQueue_.push(packet);
	//PRO_END("enq");

	tps_send_++;

	/// TODO: SendPost() 밖에서 iocount++ 하고, 세션락 해제는 어떰?
	/// 호출전 iocount가 0이 가능
	//SendPost(session);

	if (session->sendPending_ == 0)
	{
		if (InterlockedIncrement(&session->ioCount_) == 1)
		{
			InterlockedDecrement(&session->ioCount_);

			session->sessionLock_.unlock();
			return false;
		}

		PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)session, nullptr);
	}

	/// 세션 삭제를 보호하기 위해 전체를 락을 물고 있을수밖에 없음?
	session->sessionLock_.unlock();

	return true;
}

void NetServer_Lock::SchedulerThread(NetServer_Lock* server)
{
	TickController tickController(1);

	int64_t cnt = 0;

	while (!server->shutdown_)
	{
		if (cnt % 10 == 0)
		{
			server->CheckRecvTimeout();
		}

		server->Monitoring();

		cnt++;

		//Sleep(1'000);
		tickController.Update();
	}
}

void NetServer_Lock::CheckRecvTimeout()
{
	std::vector<uint64_t> timeoutSessionIds;

	{
		std::lock_guard<std::recursive_mutex> lock(sessionMapLock_);

		// 락 안걸고 순회 불가능
		for (auto& pair : sessionMap_)
		{
			Session* session = pair.second;

			int64_t timeDiff = GetTickCount64() - session->lastRecvTime_;

			if (timeDiff > recvTimeoutMs)
			{
				count_recv_timeout_++;
				timeoutSessionIds.push_back(session->sessionId_);
			}
		}
	}

	for (auto& id : timeoutSessionIds)
	{
		Disconnect(id);
	}
}

//uint64_t NetServer_Lock::GetSessionId(uint64_t sessionId)
//{
//	return sessionId & SESSION_ID_MASK;
//}
//
//int NetServer_Lock::GetSessionIndex(uint64_t sessionId)
//{
//	return static_cast<int>((sessionId & SESSION_INDEX_MASK) >> SESSION_INDEX_SHIFT);
//}
