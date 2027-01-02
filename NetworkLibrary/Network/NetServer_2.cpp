#include "NetServer.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include "../Utils/TickController.h"
#include <Windows.h>


// 락을 사용하는 버전에서는 closesocket() 호출
bool NetServer::Disconnect(uint64_t sessionId)
{
	__debugbreak();

	Session* session = sessions_[GetSessionIndex(sessionId)];

	// 세션 보장용 카운트 증가
	int count;

	while (1)
	{
		count = session->ioCount_;

		if (count & RELEASE_MASK)
			return false;

		if (InterlockedCompareExchange(&session->ioCount_, count + 1, count) == count)
			break;
	}

	// 새로운 세션으로 잘못 얻었다면
	if (session->sessionId_ != sessionId)
	{
		// 새로운 세션의 카운트 감소
		ReleaseSession(session);
		return false;
	}

	count_disconnect_++;
	
	InterlockedExchange(&session->disconnectFlag_, 1);
	CancelIoEx(reinterpret_cast<HANDLE>(session->socket_), nullptr);

	//if (InterlockedExchange(&session->disconnectFlag_, 1) == 0)
	//{
	//	CancelIoEx(reinterpret_cast<HANDLE>(session->socket_), nullptr);
	//}

	//LOG("NETWORK", ELOG::ERROR_LEVEL, "Disconnect() id=0x%016llx / iocount=%d", session->sessionId_, session->ioCount_);
	
	// 세션 보장용 카운트 감소
	ReleaseSession(session);
	return true;
}

bool NetServer::SendPacket(uint64_t sessionId, Packet* packet)
{
	if (packet == nullptr)
		__debugbreak();

	// 2
	Session* session = sessions_[GetSessionIndex(sessionId)];

	// 4
	//int count = InterlockedIncrement(&session->ioCount_);
	//if (count & RELEASE_MASK)
	//{
	//	/// 다른 세션을 건드림
	//	InterlockedDecrement(&session->ioCount_);
	//}

	// 세션 보장용 카운트 증가
	while (1)
	{
		// 스택으로 사용
		int count = session->ioCount_;

		if (count & RELEASE_MASK)
			return false;

		if (InterlockedCompareExchange(&session->ioCount_, count + 1, count) == count)
			break;
	}

	// 새로운 세션으로 잘못 얻었다면
	if (session->sessionId_ != sessionId)
	{
		// 세션 보장용 카운트 감소
		ReleaseSession(session);
		return false;
	}

	if (!packet->IsEncoding())
	{
		// HACK: 헤더 변경시 수정
		packet->SetNetHeader();
		packet->Encoding();
	}

	if (session->sendQueue_.Size() >= NETSERVER_SEND_SIZE)
	{
		Disconnect(sessionId);
		// 세션 보장용 카운트 감소
		ReleaseSession(session);
		return false;
	}

	/// char* 링버퍼
	//session->sendQueue_.Lock();

	//session->sendQueue_.Enqueue(packet->GetHeaderPtr(), packet->GetHeaderSize() + packet->UseSize());

	//session->sendQueue_.Unlock();

	//packet->Free();

	/// Packet* 큐
	packet->AddRef();

	session->sendQueue_.Enqueue(packet);

	tps_send_++;
	
	//LOG("NETWORK", ELOG::ERROR_LEVEL, "SendPacket() id=0x%016llx / count=%d", session->sessionId_, session->ioCount_);

	//SendPost(session);

	if (session->sendPending_ == 0)
	{
		InterlockedIncrement(&session->ioCount_);
		PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)session, nullptr);
	}

	// 세션 보장용 카운트 감소
	ReleaseSession(session);
	return true;
}

void NetServer::SchedulerThread(NetServer* server)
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

void NetServer::CheckRecvTimeout()
{
	for (auto& session : sessions_)
	{
		uint64_t sessionId = session->sessionId_;

		if (session->ioCount_ == 0)
			continue;

		// 세션 보장용 카운트 증가
		int count;
		bool flag = false;

		while (1)
		{
			count = session->ioCount_;

			if (count & RELEASE_MASK)
			{
				flag = true;
				break;
			}				

			if (InterlockedCompareExchange(&session->ioCount_, count + 1, count) == count)
				break;
		}

		if (flag)
			continue;

		int64_t timeDiff = GetTickCount64() - session->lastRecvTime_;

		if (timeDiff > recvTimeoutMs)
		{
			count_recv_timeout_++;
			Disconnect(sessionId);

			LOG("NETWORK", ELOG::SYSTEM_LEVEL, "timeout / id=0x%016llx", session->sessionId_);
		}

		// 세션 보장용 카운트 감소
		ReleaseSession(session);
	}
}

uint64_t NetServer::GetSessionId(uint64_t sessionId)
{
	return sessionId & SESSION_ID_MASK;
}

int NetServer::GetSessionIndex(uint64_t sessionId)
{
	return static_cast<int>((sessionId & SESSION_INDEX_MASK) >> SESSION_INDEX_SHIFT);
}

std::string NetServer::GetSessionIp(uint64_t sessionId)
{
	Session* session = sessions_[GetSessionIndex(sessionId)];
	return session->ip_;
}
