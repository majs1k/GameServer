#include "NetServer_Lock.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include <Windows.h>


void NetServer_Lock::RecvPost(Session* session)
{
	ZeroMemory(&session->recvOverlapped_.overlapped_, sizeof(WSAOVERLAPPED));

	WSABUF wsaBuf[2];
	DWORD flags = 0;
	int bufferCount = 1;

	wsaBuf[0].buf = session->recvQueue_.GetRearBufferPtr();
	wsaBuf[0].len = session->recvQueue_.DirectEnqueueSize();

	if (session->recvQueue_.FreeSize() != session->recvQueue_.DirectEnqueueSize())
	{
		wsaBuf[1].buf = session->recvQueue_.GetBufferPtr();
		wsaBuf[1].len = session->recvQueue_.FreeSize() - session->recvQueue_.DirectEnqueueSize();

		bufferCount = 2;
	}

	session->sessionLock_.lock();

	if (session->disconnectFlag_ == true)
	{
		session->sessionLock_.unlock();
		return;
	}

	int	retval = WSARecv(session->socket_, wsaBuf, bufferCount, nullptr, &flags, (WSAOVERLAPPED*)&session->recvOverlapped_, NULL);

	session->sessionLock_.unlock();

	if (retval == SOCKET_ERROR)
	{
		int error = WSAGetLastError();

		if (error == ERROR_IO_PENDING)
			return;

		// 10053 shutdown 시 알수 없는 이유로  매우 적은 확률로 이 에러가 발생
		if (error == WSAECONNRESET || error == WSAESHUTDOWN || error == WSAECONNABORTED || error == WSAEINTR)
		{
			ReleaseSession(session);
			return;
		}

		// 10038 내가 연결을 끊었을때 (closesocket)
		// 락 버전에서는 Disconnect() 호출시 가능
		if (error == WSAENOTSOCK)
		{
			ReleaseSession(session);
			return;
		}

		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSARecv() error=%d / id=0x%016llx", error, session->sessionId_);
		__debugbreak();
		ReleaseSession(session);
	}
}

void NetServer_Lock::CompleteRecv(Session* session, int numOfBytes)
{
	session->lastRecvTime_ = GetTickCount64();

	session->recvQueue_.MoveRear(numOfBytes);

	if (session->recvQueue_.IsFull())
	{
		//LOG("NETWORK", ELOG::ERROR_LEVEL, "recvQ full / id=0x%016llx", session->sessionId_);
		ReleaseSession(session);
		return;
	}

	while (1)
	{
		int useSize = session->recvQueue_.UseSize();

		NET_HEADER header;

		if (useSize < sizeof(header))
			break;

		session->recvQueue_.Peek((char*)&header, sizeof(header));

		/// 헤더 코드 확인
		if (header.code_ != PACKET_CODE)
		{
			//LOG("NETWORK", ELOG::ERROR_LEVEL, "recv code error / id=0x%016llx", session->sessionId_);
			ReleaseSession(session);
			return;
		}

		int bodySize = header.size_;

		if (bodySize < 0 || PACKET_MAX_SIZE < bodySize)
		{
			//LOG("NETWORK", ELOG::ERROR_LEVEL, "recv body size error / id=0x%016llx", session->sessionId_);
			ReleaseSession(session);
			return;
		}

		if (useSize < sizeof(header) + bodySize)
			break;

		//Packet* packet = new Packet();
		Packet* packet = packetPool_.Alloc();
		packet->Initialize(sizeof(header));

		// 헤더 + 바디 전부 디큐
		session->recvQueue_.Dequeue(packet->GetHeaderPtr(), sizeof(header) + bodySize);

		// 메세지 사이즈만큼 무브
		packet->MoveWritePos(bodySize);

		/// 디코딩
		packet->Decoding();

		if (!packet->IsValidChecksum())
		{
			//LOG("NETWORK", ELOG::ERROR_LEVEL, "recv checksum error / id=0x%016llx", session->sessionId_);
			ReleaseSession(session);
			packet->Free();
			return;
		}

		tps_recv_++;

		//unsigned short type;
		//*packet >> type;

		OnRecv(session->sessionId_, packet);

		//bool success;

		//tps_update_++;
		//success = dispatcher_.DispatchPacket(session->sessionId_, packet, type);

		//if (!success)
		//{
		//	Disconnect(session->sessionId_);
		//}

		packet->Free();
	}

	int c = InterlockedIncrement(&session->ioCount_);
	RecvPost(session);
	ReleaseSession(session);
}


#define MAX_WSABUF 100

void NetServer_Lock::SendPost(Session* session)
{
	if (InterlockedExchange(&session->sendPending_, 1) == 1)
		return;

	ZeroMemory(&session->sendOverlapped_.overlapped_, sizeof(WSAOVERLAPPED));

	/// TODO: 추후 삭제?
	session->sessionLock_.lock();

	//int count = min(session->sendQueue_.UseSize(), MAX_WSABUF);
	int count = min(session->sendQueue_.size(), MAX_WSABUF);

	if (count <= 0)
	{
		InterlockedExchange(&session->sendPending_, 0);

		session->sessionLock_.unlock();
		return;
	}

	WSABUF wsaBuf[MAX_WSABUF];

	for (int i = 0; i < count; i++)
	{
		Packet* packet = session->sendQueue_.front();
		session->sendQueue_.pop();

		wsaBuf[i].buf = packet->GetHeaderPtr();
		wsaBuf[i].len = packet->GetHeaderSize() + packet->UseSize();

		session->sendPostQueue_.push(packet);
	}

	if (session->disconnectFlag_ == true)
	{
		session->sessionLock_.unlock();
		return;
	}

	/// 수정
	if (InterlockedIncrement(&session->ioCount_) == 1)
	{
		session->sessionLock_.unlock();
		return;
	}

	int retval = WSASend(session->socket_, wsaBuf, count, nullptr, 0, (WSAOVERLAPPED*)&(session->sendOverlapped_), NULL);

	session->sessionLock_.unlock();

	if (retval == SOCKET_ERROR)
	{
		int error = WSAGetLastError();

		if (error == ERROR_IO_PENDING)
			return;

		// 10022 shutdown 시 알수 없는 이유로  매우 적은 확률로 이 에러가 발생
		if (error == WSAECONNRESET || error == WSAESHUTDOWN || error == WSAECONNABORTED || error == WSAEINVAL)
		{
			ReleaseSession(session);
			return;
		}

		// 10038 내가 연결을 끊었을때 (closesocket)
		// 락 버전에서는 Disconnect() 호출시 가능
		if (error == WSAENOTSOCK)
		{
			ReleaseSession(session);
			return;
		}

		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSASend() error=%d / id=0x%016llx", error, session->sessionId_);
		__debugbreak();
		ReleaseSession(session);
		return;
	}
}

void NetServer_Lock::CompleteSend(Session* session, int numOfBytes)
{
	while (1)
	{
		if (session->sendPostQueue_.empty())
			break;

		Packet* packet = session->sendPostQueue_.front();
		session->sendPostQueue_.pop();
		packet->Free();
	}

	InterlockedExchange(&session->sendPending_, 0);

	session->sessionLock_.lock();

	int size = session->sendQueue_.size();

	session->sessionLock_.unlock();

	if (size > 0)
	{
		SendPost(session);
	}

	ReleaseSession(session);
}

void NetServer_Lock::ReleaseSession(Session* session)
{
	if (InterlockedDecrement(&session->ioCount_) == 0)
	{
		{
			std::lock_guard<std::recursive_mutex> lock(sessionMapLock_);

			if (sessionMap_.find(session->sessionId_) == sessionMap_.end())
				__debugbreak();

			sessionMap_.erase(session->sessionId_);

			session->sessionLock_.lock();
		}

		/// 디버깅
		//{
		//	std::lock_guard<std::mutex> lock(debuggingLock_);
		//
		//	auto it = debuggingMap_.find(session->sessionId_);
		//
		//	if (it == debuggingMap_.end())
		//	{
		//		__debugbreak();
		//	}
		//
		//	debuggingMap_.erase(it);
		//}

		uint64_t sessionId = session->sessionId_;

		session->Clear();
		sessionCount_--;

		//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "session release / id=0x%016llx / socket=%d", session->sessionId_, session->socket_);

		/// accept 스레드 사용 시
		//closesocket(session->socket_);

		if (session->disconnectFlag_ == false)
		{
			closesocket(session->socket_);
		}

		session->sessionLock_.unlock();

		sessionPool_.Free(session);

		/// AcceptEx() 사용 시
		//AcceptPost(session);

		// 컨텐츠에 세션 종료를 알림
		OnRelease(sessionId);
	}
}

//void NetServer_Lock::ReleaseSession_NoLock(Session* session)
//{
//	if (InterlockedDecrement(&session->ioCount_) == 0)
//	{
//		{
//			std::lock_guard<std::recursive_mutex> lock(sessionMapLock_);
//
//			if (sessionMap_.find(session->sessionId_) == sessionMap_.end())
//				__debugbreak();
//
//			sessionMap_.erase(session->sessionId_);
//		}
//
//		uint64_t sessionId = session->sessionId_;
//
//		session->Clear();
//		sessionCount_--;
//
//		LOG("NETWORK", ELOG::SYSTEM_LEVEL, "session release / id=0x%016llx / socket=%d", session->sessionId_, session->socket_);
//
//		/// accept 스레드 사용 시
//		closesocket(session->socket_);
//		sessionPool_.Free(session);
//
//		/// AcceptEx() 사용 시
//		//AcceptPost(session);
//
//		// 컨텐츠에 세션 종료를 알림
//		OnRelease(sessionId);
//	}
//}
