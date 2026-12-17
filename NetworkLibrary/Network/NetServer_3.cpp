#include "NetServer.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include <Windows.h>


void NetServer::RecvPost(Session* session)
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

		// 1168 ERROR_NOT_FOUND
		// CancelIO 적용후, dummy attack시 발생?
		//if (error == ERROR_NOT_FOUND)
		//{
		//	ReleaseSession(session);
		//	return;
		//}

		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSARecv() error=%d / id=0x%016llx", error, session->sessionId_);
		// TODO: 확인
		//__debugbreak();
		ReleaseSession(session);
	}
}

void NetServer::CompleteRecv(Session* session, int numOfBytes)
{
	session->lastRecvTime_ = GetTickCount64();

	/// 디버깅용
	//int cc = session->ioCount_;

	session->recvQueue_.MoveRear(numOfBytes);

	if (session->recvQueue_.IsFull())
	{
		//LOG("NETWORK", ELOG::ERROR_LEVEL, "recvQ full / id=0x%016llx", session->sessionId_);
		ReleaseSession(session);
		return;
	}

	int cnt = 0;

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
		cnt++;

		/// rpc x group o
		if (session->group_)
		{
			unsigned short type;
			*packet >> type;

			GroupMessage* message = groupMessagePool_.Alloc();
			message->Initialize(packet, GROUP_NETWORK_PACKET, type);

			//PRO_BEGIN("Enqueue");

			session->messageQueue_.Enqueue(message);

			//PRO_END("Enqueue");

			count_session_message_++;
		}
		/// rpc x group x
		else
		{
			OnRecv(session->sessionId_, packet);

			packet->Free();
		}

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

		//packet->Free();
	}

	//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "CompleteRecv() id=0x%016llx / size = %d", session->sessionId_, cnt);

	int c = InterlockedIncrement(&session->ioCount_);

	RecvPost(session);

	/// 추가
	if (InterlockedCompareExchange(&session->disconnectFlag_, 0, 0) == 1)
	{
		CancelIoEx(reinterpret_cast<HANDLE>(session->socket_), nullptr);
	}

	ReleaseSession(session);
}


//void NetServer::RecvPost(Session* session)
//{
//	ZeroMemory(&session->recvOverlapped_.overlapped_, sizeof(WSAOVERLAPPED));
//
//	WSABUF wsaBuf;
//	DWORD flags = 0;
//
//	wsaBuf.buf = session->recvPacket_->GetRearBufferPtr();
//	wsaBuf.len = session->recvPacket_->FreeSize();
//
//	int retval = WSARecv(session->socket_, &wsaBuf, 1, nullptr, &flags, (WSAOVERLAPPED*)&session->recvOverlapped_, NULL);
//
//	if (retval == SOCKET_ERROR)
//	{
//		int error = WSAGetLastError();
//
//		if (error == ERROR_IO_PENDING)
//			return;
//
//		if (error == WSAECONNRESET || error == WSAESHUTDOWN)
//		{
//			ReleaseSession(session);
//			return;
//		}
//
//		// 10038 내가 연결을 끊었을때 (closesocket)
//		// 세션 정리때 소켓을 닫는 구조라 이 에러가 정상적인 상황에선 불가능
//		if (error == WSAENOTSOCK)
//		{
//			__debugbreak();
//			ReleaseSession(session);
//			return;
//		}
//
//		// 정확한 원인은 모르나 내쪽에서 소켓 닫았을 확률 높은 것 같음
//		if (error == WSAECONNABORTED)
//		{
//			ReleaseSession(session);
//			return;
//		}
//
//		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSARecv() error=%d / id=0x%016llx", error, session->sessionId_);
//		__debugbreak();
//		ReleaseSession(session);
//	}
//}
//
//void NetServer::CompleteRecv(Session* session, int numOfBytes)
//{
// 	/// 추가
//	session->lastRecvTime_ = GetTickCount64();
// 
//	int useSize = session->recvPacket_->UseSize();
//	int processedBytes = 0;
//	int totalBytes = numOfBytes + useSize;
//	int remainBytes = totalBytes;
//	int headerSize = sizeof(NET_HEADER);
//	bool completeFirstLoop = false;
//
//	if (totalBytes >= PACKET_CAPACITY)
//	{
//		LOG("NETWORK", ELOG::ERROR_LEVEL, "recvQueue full");
//		ReleaseSession(session);
//		return;
//	}
//
//	session->recvPacket_->MoveWritePos(-useSize);
//
//	while (1)
//	{
//		if (remainBytes < headerSize)
//			break;
//
//		/// 헤더 코드 확인
//		unsigned char code = reinterpret_cast<NET_HEADER*>(session->recvPacket_->GetHeaderPtr() + processedBytes)->code_;
//
//		if (code != NET_CODE)
//		{
//			LOG("NETWORK", ELOG::ERROR_LEVEL, "recv code error / id=0x%016llx", session->sessionId_);
//			ReleaseSession(session);
//			return;
//		}
//
//		int bodySize = reinterpret_cast<NET_HEADER*>(session->recvPacket_->GetHeaderPtr() + processedBytes)->size_;
//
//		if (bodySize < 0)
//		{
//			LOG("NETWORK", ELOG::ERROR_LEVEL, "recv body size error / id=0x%016llx", session->sessionId_);
//			ReleaseSession(session);
//			return;
//		}
//
//		if (remainBytes - headerSize < bodySize)
//			break;
//
//		if (!completeFirstLoop)
//		{
//			session->recvPacket_->MoveWritePos(headerSize + bodySize);
//			session->recvPacket_->MoveReadPos(headerSize);
//
//			/// 디코딩
//			session->recvPacket_->Decoding();
//
//			if (!session->recvPacket_->IsValidChecksum())
//			{
//				LOG("NETWORK", ELOG::ERROR_LEVEL, "recv checksum error / id=0x%016llx", session->sessionId_);
//				ReleaseSession(session);
//				return;
//			}
//
//			processedBytes += (headerSize + bodySize);
//			remainBytes = totalBytes - processedBytes;
//
//			++tps_recv_;
//			OnRecv(session->sessionId_, session->recvPacket_);
//
//			completeFirstLoop = true;
//
//			// 테스트용
//			//break;
//		}
//		else
//		{
//			Packet* packet = packetPool_.Alloc();
//			packet->Clear(headerSize);
//
//			packet->Write(session->recvPacket_->GetHeaderPtr() + processedBytes, headerSize + bodySize);
//			packet->MoveReadPos(headerSize);
//
//			/// 디코딩
//			packet->Decoding();
//
//			if (!packet->IsValidChecksum())
//			{
//				LOG("NETWORK", ELOG::ERROR_LEVEL, "recv checksum error / id=0x%016llx", session->sessionId_);
//				ReleaseSession(session);
//
//				packet->Free();
//				return;
//			}
//
//			processedBytes += (headerSize + bodySize);
//			remainBytes = totalBytes - processedBytes;
//
//			++tps_recv_;
//			OnRecv(session->sessionId_, packet);
//
//			packet->Free();
//		}
//	}
//
//	// TODO: 삭제
//	//while (1)
//	//{
//	//	if (remainBytes < headerSize)
//	//		break;
//
//	//	NET_HEADER* header = reinterpret_cast<NET_HEADER*>(session->recvPacket_->GetHeaderPtr() + processedBytes);
//
//	//	if (header->code_ != NET_CODE)
//	//	{
//	//		ReleaseSession(session);
//	//		return;
//	//	}
//
//	//	int bodySize = header->size_;
//
//	//	if (bodySize < 0)
//	//	{
//	//		ReleaseSession(session);
//	//		return;
//	//	}
//
//	//	if (remainBytes - headerSize < bodySize)
//	//		break;
//
//	//	int packetSize = headerSize + bodySize;
//
//
//	//	Packet* packet = packetPool_.Alloc();
//	//	packet->Clear(headerSize);
//
//	//	packet->Write(session->recvPacket_->GetHeaderPtr() + processedBytes, packetSize);
//	//	packet->MoveReadPos(headerSize);
//
//	//	packet->Decoding();
//
//	//	if (!packet->IsValidChecksum())
//	//	{
//	//		ReleaseSession(session);
//	//		packet->Free();
//	//		return;
//	//	}
//
//	//	processedBytes += packetSize;
//	//	remainBytes = totalBytes - processedBytes;
//
//	//	++tps_recv_;
//
//	//	OnRecv(session->sessionId_, packet);
//
//	//	packet->Free();
//	//}
//
//
//	Packet* newPacket = packetPool_.Alloc();
//	newPacket->Clear(headerSize);
//
//	if (remainBytes > 0)
//	{
//		newPacket->Write(session->recvPacket_->GetHeaderPtr() + processedBytes, remainBytes);
//	}
//
//	session->recvPacket_->Free();
//	session->recvPacket_ = newPacket;
//
//	// WSARecv() 이전에 호출
//	InterlockedIncrement(&session->ioCount_);
//	RecvPost(session);
//	ReleaseSession(session);
//}

/// Packet*

#define MAX_WSABUF 100

void NetServer::SendPost(Session* session)
{
	if (InterlockedExchange(&session->sendPending_, 1) == 1)
		return;

	ZeroMemory(&session->sendOverlapped_.overlapped_, sizeof(WSAOVERLAPPED));

	int count = min(session->sendQueue_.Size(), MAX_WSABUF);

	//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "SendPost() id=0x%016llx / size = %d", session->sessionId_, session->sendQueue_.Size());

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

	//LOG("NETWORK", ELOG::ERROR_LEVEL, "WSASend() id=0x%016llx / count=%d", session->sessionId_, session->ioCount_);

	int c = InterlockedIncrement(&session->ioCount_);

	int retval = WSASend(session->socket_, wsaBuf, count, nullptr, 0, (WSAOVERLAPPED*)&(session->sendOverlapped_), NULL);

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

void NetServer::CompleteSend(Session* session, int numOfBytes)
{
	int s = session->sendPostQueue_.size();

	//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "CompleteSend() id=0x%016llx / size = %d", session->sessionId_, s);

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


//void NetServer::SendPost(Session* session)
//{
//	if (InterlockedExchange(&session->sendPending_, 1) == 1)
//		return;
//
//	ZeroMemory(&session->sendOverlapped_.overlapped_, sizeof(WSAOVERLAPPED));
//
//	WSABUF wsaBuf[2];
//
//	session->sendQueue_.Lock();
//
//	DWORD directSize = session->sendQueue_.DirectDequeueSize();
//	DWORD useSize = session->sendQueue_.UseSize();
//
//	wsaBuf[0].buf = session->sendQueue_.GetFrontBufferPtr();
//	wsaBuf[0].len = min(directSize, useSize);
//
//	DWORD bufferCount = 1;
//
//	if (useSize > directSize)
//	{
//		wsaBuf[1].buf = session->sendQueue_.GetBufferPtr();
//		wsaBuf[1].len = useSize - directSize;
//		bufferCount = 2;
//	}
//
//	session->sendQueue_.Unlock();
//
//	InterlockedIncrement(&session->ioCount_);
//
//	int retval = WSASend(session->socket_, wsaBuf, bufferCount, nullptr, 0, (WSAOVERLAPPED*)&session->sendOverlapped_, nullptr);
//
//	if (retval == SOCKET_ERROR)
//	{
//		int error = WSAGetLastError();
//
//		if (error == ERROR_IO_PENDING)
//			return;
//
//		// 10022 shutdown 시 알수 없는 이유로 매우 적은 확률로 이 에러가 발생
//		if (error == WSAECONNRESET || error == WSAESHUTDOWN || error == WSAECONNABORTED || error == WSAEINVAL)
//		{
//			ReleaseSession(session);
//			return;
//		}
//
//		// 10038 내가 연결을 끊었을때 (closesocket)
//		// 세션 정리때 소켓을 닫는 구조라 이 에러가 정상적인 상황에선 불가능
//		if (error == WSAENOTSOCK)
//		{
//			__debugbreak();
//			ReleaseSession(session);
//			return;
//		}
//
//		LOG("NETWORK", ELOG::ERROR_LEVEL, "WSASend() error=%d / id=0x%016llx", error, session->sessionId_);
//		__debugbreak();
//		ReleaseSession(session);
//		return;
//	}
//}
//
//void NetServer::CompleteSend(Session* session, int numOfBytes)
//{
//	session->sendQueue_.Lock();
//
//	session->sendQueue_.MoveFront(numOfBytes);
//
//	InterlockedExchange(&session->sendPending_, 0);
//
//	int size = session->sendQueue_.UseSize();
//
//	session->sendQueue_.Unlock();
//
//	if (size > 0)
//	{
//		SendPost(session);
//	}
//
//	ReleaseSession(session);
//}

void NetServer::ReleaseSession(Session* session)
{
	int c = InterlockedDecrement(&session->ioCount_);

	if (c == 0)
	{
		if (InterlockedCompareExchange(&session->ioCount_, RELEASE_MASK, 0) != 0)
			return;

		/// 디버깅
		//{
		//	std::lock_guard<std::mutex> lock(debuggingLock_);

		//	auto it = debuggingMap_.find(session->sessionId_);

		//	if (it == debuggingMap_.end())
		//	{
		//		__debugbreak();
		//	}

		//	debuggingMap_.erase(it);
		//}

		//LOG("NETWORK", ELOG::SYSTEM_LEVEL, "session release / id=0x%016llx", session->sessionId_);

		/// accept 스레드 사용 시
		closesocket(session->socket_);
		sessionCount_--;

		/// AcceptEx() 사용 시
		//AcceptPost(session);

		// 컨텐츠에 세션 종료를 알림
		if (session->group_)
		{
			GroupMessage* message = groupMessagePool_.Alloc();
			message->Initialize(nullptr, GROUP_RELEASE);

			session->messageQueue_.Enqueue(message);
		}
		else
		{
			session->Clear();
			OnRelease(session->sessionId_);

			int index = GetSessionIndex(session->sessionId_);
			sessionIndexPool_.Push(index);
		}
	}
}
