#include "LanServer_Lock.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include <Windows.h>


bool LanServer::Disconnect(uint64_t sessionId)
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
	closesocket(session->socket_);
	
	session->sessionLock_.unlock();
	return true;
}

bool LanServer::SendPacket(uint64_t sessionId, Packet* packet)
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

		/// TODO: lock_guard 사용방법?
		session->sessionLock_.lock();
	}

	// HACK: 헤더 변경시 수정
	packet->SetLanHeader();

	if (session->sendQueue_.size() >= SEND_SIZE)
	{
		Disconnect(sessionId);

		session->sessionLock_.unlock();

		return false;
	}

	/// char* 링버퍼 용도
	//session->sendQueue_.Enqueue(packet->GetBufferPtr(), packet->TotalUseSize());
	//delete packet;

	/// Packet* 링버퍼 용도
	packet->AddRef();
	session->sendQueue_.push(packet);

	tps_send_++;

	/// 기존 방식
	//SendPost(session);

	/// Send Thread 전달
	InterlockedIncrement(&session->ioCount_);
	PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)session, nullptr);

	session->sessionLock_.unlock();

	return true;
}

void LanServer::SchedulerThread(LanServer* server)
{
	int64_t cnt = 0;

	while (!server->shutdown_)
	{
		if (cnt % 20 == 0)
		{
			server->CheckIdleTimeout();
		}

		server->Monitoring();

		server->CheckInitialTimeout();

		cnt++;

		Sleep(1'000);
	}
}

void LanServer::CheckInitialTimeout()
{
	/// TODO: 세션 정보 복사?

	for (auto& it : sessionMap_)
	{
		/// TODO: 문법?
		Session* session = it.second;

		if (session->lastRecvTime_ != 0)
			break;

		int64_t timeDiff = GetTickCount64() - session->acceptTime_;

		if (timeDiff > INITIAL_TIMEOUT_MS)
		{
			count_timeout_++;
			Disconnect(session->sessionId_);
		}
	}
}

void LanServer::CheckIdleTimeout()
{
	//for (auto& session : sessions_)
	//{
	//	if (session->ioCount_ == 0)
	//		continue;

	//	bool releasePending = false;
	//	// 세션 보장용 카운트 증가
	//	while (1)
	//	{
	//		int count = session->ioCount_;

	//		if (count & RELEASE_MASK)
	//		{
	//			releasePending = true;
	//			break;
	//		}

	//		if (InterlockedCompareExchange(&session->ioCount_, count + 1, count) == count)
	//			break;
	//	}

	//	if (releasePending == true)
	//		continue;

	//	if (session->lastRecvTime_ == 0)
	//		break;

	//	int64_t timeDiff = GetTickCount64() - session->lastRecvTime_;

	//	if (timeDiff > IDLE_TIMEOUT_MS)
	//	{
	//		count_timeout_++;
	//		Disconnect(session->sessionId_);
	//	}

	//	// 세션 보장용 카운트 감소
	//	ReleaseSession(session);
	//}
}

uint64_t LanServer::GetSessionId(uint64_t sessionId)
{
	return sessionId & SESSION_ID_MASK;
}

int LanServer::GetSessionIndex(uint64_t sessionId)
{
	return static_cast<int>((sessionId & SESSION_INDEX_MASK) >> SESSION_INDEX_SHIFT);
}

//void LanServer::ContentsThread(LanServer* server)
//{
//	while (!server->shutdown_)
//	{
//		server->ProcessMessageQueue();
//	}
//}
//
//void LanServer::ProcessMessageQueue()
//{
//	while (1)
//	{
//		Message* message;
//		bool ret = messageQueue_.Dequeue(message);
//
//		if (ret == false)
//			break;
//
//		uint64_t sessionId = message->sessionId_;
//		Packet* packet = message->packet_;
//		ushort protocol = message->protocol_;
//		ushort type = message->type_;
//
//
//		ProcessPacket(sessionId, packet, protocol, type);
//
//		if (packet != nullptr)
//		{
//			packet->Free();
//		}
//
//		messagePool_.Free(message);
//	}
//}
//
//void LanServer::ProcessPacket(uint64_t sessionId, Packet* packet, ushort protocol, ushort type)
//{
//	bool success;
//
//	if (protocol == NETWORK_PACKET_PROTOCOL)
//	{
//		tps_network_++;
//		success = dispatcher_.DispatchPacket(sessionId, packet, type);
//	}
//	else
//	{
//		success = OnRecvPacket(sessionId, packet, protocol);
//	}
//
//	if (!success)
//	{
//		Disconnect(sessionId);
//	}
//}
