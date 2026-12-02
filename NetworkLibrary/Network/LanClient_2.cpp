#include "LanClient.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include <Windows.h>


bool LanClient::Disconnect(uint64_t sessionId)
{
	closesocket(session_->socket_);
	return true;
}

bool LanClient::SendPacket(uint64_t sessionId, Packet* packet)
{
	if (packet == nullptr)
		__debugbreak();

	// HACK: 헤더 변경시 수정
	packet->SetLanHeader();

	if (session_->sendQueue_.size() >= SEND_SIZE)
	{
		Disconnect(sessionId);
		return false;
	}

	/// char* 링버퍼 용도
	//session->sendQueue_.Enqueue(packet->GetBufferPtr(), packet->TotalUseSize());
	//delete packet;

	/// Packet* 링버퍼 용도
	packet->AddRef();
	session_->sendQueue_.push(packet);

	/// 기존 방식
	//SendPost(session);

	/// Send Thread 전달
	InterlockedIncrement(&session_->ioCount_);
	PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)session_, nullptr);

	return true;
}
