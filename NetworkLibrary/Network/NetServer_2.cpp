#include "NetServer.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include "../Utils/TickController.h"
#include <Windows.h>


// 락을 사용하는 버전에서는 closesocket() 호출
bool NetServer::Disconnect(uint64_t sessionId)
{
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

	//LOG("NETWORK", ELOG::ERROR_LEVEL, "Disconnect() id=0x%016llx / iocount=%d", session->sessionId_, count+1);

	CancelIoEx(reinterpret_cast<HANDLE>(session->socket_), nullptr);

	// shutdown은 서버에서 절대 사용하지 않음. FIN을 보내는 행위는 절대 금지
	//shutdown(session->socket_, SD_BOTH);

	//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "session disconn / id=0x%016llx / so=0x%016llx", session->sessionId_, session->socket_);
	// 세션 보장용 카운트 감소
	ReleaseSession(session);
	return true;
}

bool NetServer::SendPacket(uint64_t sessionId, Packet* packet)
{
	if (packet == nullptr)
		__debugbreak();

	Session* session = sessions_[GetSessionIndex(sessionId)];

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

	if (session->sendQueue_.Size() >= SEND_SIZE)
	{
		Disconnect(sessionId);
		// 세션 보장용 카운트 감소
		ReleaseSession(session);
		return false;
	}

	/// char* 링버퍼 용도
	//session->sendQueue_.Enqueue(packet->GetBufferPtr(), packet->TotalUseSize());
	//delete packet;

	/// Packet* 링버퍼 용도
	packet->AddRef();
	session->sendQueue_.Enqueue(packet);

	tps_send_++;

	//SendPost(session);

	InterlockedIncrement(&session->ioCount_);
	PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)session, nullptr);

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
			server->CheckAcceptTimeout();
			server->CheckRecvTimeout();
		}

		server->Monitoring();

		cnt++;

		//Sleep(1'000);
		tickController.Update();
	}
}

void NetServer::CheckAcceptTimeout()
{
	for (auto& session : sessions_)
	{
		uint64_t sessionId = session->sessionId_;

		if (session->ioCount_ == 0)
			continue;

		if (session->ioCount_ & RELEASE_MASK)
			continue;

		if (session->lastRecvTime_ != 0)
			continue;

		int64_t timeDiff = GetTickCount64() - session->acceptTime_;

		if (timeDiff > acceptTimeoutMs)
		{
			//__debugbreak();
			count_accept_timeout_++;
			Disconnect(sessionId);
		}
	}
}

void NetServer::CheckRecvTimeout()
{
	for (auto& session : sessions_)
	{
		uint64_t sessionId = session->sessionId_;

		if (session->ioCount_ == 0)
			continue;

		if (session->ioCount_ & RELEASE_MASK)
			continue;

		if (session->lastRecvTime_ == 0)
			continue;

		int64_t timeDiff = GetTickCount64() - session->lastRecvTime_;

		if (timeDiff > recvTimeoutMs)
		{
			count_recv_timeout_++;
			Disconnect(sessionId);
		}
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
