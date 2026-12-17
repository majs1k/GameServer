#include "LanServer.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include <Windows.h>


void LanServer::RecvPost(Session* session)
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
	int retval = WSARecv(session->socket_, wsaBuf, bufferCount, nullptr, &flags, (WSAOVERLAPPED*)&session->recvOverlapped_, NULL);

	if (retval == SOCKET_ERROR)
	{
		int error = WSAGetLastError();

		if (error == ERROR_IO_PENDING)
			return;

		// 10053 shutdown 시 알수 없는 이유로  매우 적은 확률로 이 에러가 발생
		if (error == WSAECONNRESET || error == WSAESHUTDOWN || error == WSAECONNABORTED)
		{
			ReleaseSession(session);
			return;
		}

		// 10038 내가 연결을 끊었을때 (closesocket)
		// 세션 정리때 소켓을 닫는 구조라 이 에러가 정상적인 상황에선 불가능
		//if (error == WSAENOTSOCK)
		//{
		//	__debugbreak();
		//	ReleaseSession(session);
		//	return;
		//}

		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSARecv() error=%d / id=0x%016llx", error, session->sessionId_);
		// TODO: 확인
		//__debugbreak();
		ReleaseSession(session);
	}
}

void LanServer::CompleteRecv(Session* session, int numOfBytes)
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

		LAN_HEADER header;

		if (useSize < sizeof(header))
			break;

		session->recvQueue_.Peek((char*)&header, sizeof(header));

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

		tps_recv_++;

		OnRecv(session->sessionId_, packet);
		
		/// rpc o
		//unsigned short type;
		//*packet >> type;

		//bool success;
		//tps_update_++;

		//success = rpcDispatcher_.DispatchPacket(session->sessionId_, packet, type);

		//if (!success)
		//{
		//	Disconnect(session->sessionId_);
		//}

		packet->Free();
	}

	int c = InterlockedIncrement(&session->ioCount_);

	RecvPost(session);

	/// 추가
	if (InterlockedCompareExchange(&session->disconnectFlag_, 0, 0) == 1)
	{
		CancelIoEx(reinterpret_cast<HANDLE>(session->socket_), nullptr);
	}

	ReleaseSession(session);
}


#define MAX_WSABUF 100

void LanServer::SendPost(Session* session)
{
	if (InterlockedExchange(&session->sendPending_, 1) == 1)
		return;

	ZeroMemory(&session->sendOverlapped_.overlapped_, sizeof(WSAOVERLAPPED));

	//int count = min(session->sendQueue_.UseSize(), MAX_WSABUF);
	int count = min(session->sendQueue_.Size(), MAX_WSABUF);

	if (count <= 0)
	{
		InterlockedExchange(&session->sendPending_, 0);
		return;
	}

	WSABUF wsaBuf[MAX_WSABUF];

	for (int i = 0; i < count; i++)
	{
		Packet* packet;

		session->sendQueue_.Dequeue(packet);

		wsaBuf[i].buf = packet->GetHeaderPtr();
		wsaBuf[i].len = packet->GetHeaderSize() + packet->UseSize();

		session->sendPostQueue_.push(packet);
	}

	int c = InterlockedIncrement(&session->ioCount_);

	//PRO_BEGIN("WSASend()");

	int retval = WSASend(session->socket_, wsaBuf, count, nullptr, 0, (WSAOVERLAPPED*)&(session->sendOverlapped_), NULL);

	//PRO_END("WSASend()");

	if (retval == SOCKET_ERROR)
	{
		int error = WSAGetLastError();

		if (error == ERROR_IO_PENDING)
			return;

		// 10022 shutdown 시 알수 없는 이유로  매우 적은 확률로 이 에러가 발생
		// 10004 WSAEINTR CancelIo 사용시 발생
		if (error == WSAECONNRESET || error == WSAESHUTDOWN || error == WSAECONNABORTED || error == WSAEINVAL || error == WSAEINTR)
		{
			ReleaseSession(session);
			return;
		}

		// 10038 내가 연결을 끊었을때 (closesocket)
		// 세션 정리때 소켓을 닫는 구조라 이 에러가 정상적인 상황에선 불가능
		if (error == WSAENOTSOCK)
		{
			__debugbreak();
			ReleaseSession(session);
			return;
		}

		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSASend() error=%d / id=0x%016llx", error, session->sessionId_);
		// TODO: 확인
		//__debugbreak();
		ReleaseSession(session);
		return;
	}
}

void LanServer::CompleteSend(Session* session, int numOfBytes)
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

	int size = session->sendQueue_.Size();

	if (size > 0)
	{
		SendPost(session);
	}

	ReleaseSession(session);
}

void LanServer::ReleaseSession(Session* session)
{
	int c = InterlockedDecrement(&session->ioCount_);

	if (c == 0)
	{
		if (InterlockedCompareExchange(&session->ioCount_, RELEASE_MASK, 0) != 0)
			return;

		uint64_t sessionId = session->sessionId_;

		session->Clear();
		sessionCount_--;

		//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "session release / id=0x%016llx / so=0x%016llx", session->sessionId_, session->socket_);

		/// accept 스레드 사용 시
		closesocket(session->socket_);

		int index = GetSessionIndex(session->sessionId_);
		sessionIndexPool_.Push(index);

		/// AcceptEx() 사용 시
		//AcceptPost(session);

		// 컨텐츠에 세션 종료를 알림
		OnRelease(sessionId);
	}
}
