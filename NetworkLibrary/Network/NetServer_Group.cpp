#include "NetServer.h"
#include "../Utils/Packet.h"
#include "../Utils/Group.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include <Windows.h>


bool NetServer::MoveGroup(uint64_t sessionId, Group* targetGroup)
{
	// TODO: 그룹 유효성 검사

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

	if (!session->group_)
	{
		session->group_ = targetGroup;

		GroupMessage* message = groupMessagePool_.Alloc();
		message->Initialize(nullptr, GROUP_JOIN);

		session->messageQueue_.Enqueue(message);
	}
	else
	{
		GroupMessage* message = groupMessagePool_.Alloc();
		message->Initialize(nullptr, GROUP_LEAVE);

		session->messageQueue_.Enqueue(message);

		GroupMessage* message1 = groupMessagePool_.Alloc();
		message1->Initialize(nullptr, GROUP_JOIN);

		session->messageQueue_.Enqueue(message1);

		session->targetGroup_ = targetGroup;
	}

	// 세션 보장용 카운트 감소
	ReleaseSession(session);
	return true;
}

void NetServer::ProcessGroupMessageQueue(Session* session, Group* group)
{
	while (1)
	{
		/// 세션의 그룹 변화를 감지하고 리턴
		if (group != session->group_)
			return;

		/// 한꺼번에 꺼낸다는 불가능. 언제 그룹이 바뀔지 몰라서.
		GroupMessage* message;
		bool ret = session->messageQueue_.Dequeue(message);

		if (ret == false)
			break;

		Packet* packet = message->packet_;
		unsigned short protocol = message->protocol_;
		unsigned short type = message->type_;

		group->tps_update_++;

		ProcessGroupPacket(session, packet, protocol, type, group);

		if (packet != nullptr)
		{
			packet->Free();
		}

		groupMessagePool_.Free(message);
	}
}

void NetServer::ProcessGroupPacket(Session* session, Packet* packet, unsigned short protocol, unsigned short type, Group* group)
{
	bool success = true;

	switch (protocol)
	{
	case GROUP_NETWORK_PACKET:

		count_session_message_--;

		success = group->groupDispatcher_.DispatchPacket(session->sessionId_, packet, type);
		break;

	case GROUP_JOIN:

		group->count_join_++;
		success = group->OnGroupJoin(session->sessionId_);
		break;

	case GROUP_LEAVE:

		group->count_leave_++;
		success = group->OnGroupLeave(session->sessionId_);

		/// 여기서 무조건 해야지 변경된 그룹에서 세션 메세지큐 처리 가능
		session->group_ = session->targetGroup_;
		session->targetGroup_ = nullptr;
		break;

	case GROUP_RELEASE:
	{
		group->count_leave_++;
		success = group->OnGroupLeave(session->sessionId_);

		session->Clear();

		// TODO: session Clear() 함수 안으로 이동 (MessagePool을 전역함수로?...)
		while (1)
		{
			GroupMessage* message;

			bool ret = session->messageQueue_.Dequeue(message);

			if (ret == false)
				break;

			groupMessagePool_.Free(message);
		}

		OnRelease(session->sessionId_);

		int index = GetSessionIndex(session->sessionId_);
		sessionIndexPool_.Push(index);
	}
	break;

	default:

		__debugbreak();
	}

	if (!success)
	{
		Disconnect(session->sessionId_);
	}
}

void NetServer::RegisterGroup(Group* group)
{
	group->groupThread_ = std::thread(GroupThread, this, group);

	group->event_ = CreateEvent(NULL, FALSE, FALSE, NULL);
}

void NetServer::GroupThread(NetServer* server, Group* group)
{
	server->GroupFunc(group);
}

void NetServer::GroupFunc(Group* group)
{
	while (1)
	{
		if (isSessionInit_)
			break;
	}

	while (!shutdown_)
	{
		for (int i = 0; i < sessionMax_; i++)
		{
			Session* session = sessions_[i];

			if (session->group_ != group)
				continue;

			// 1
			/// 세션의 그룹이 있으면, 그룹 정리 모두 완료후 세션이 반환되므로 동기화 걱정 x
			ProcessGroupMessageQueue(session, group);

			// 2
			//group->workerCount_++;
			///// TODO: 그룹 메세지 > 0 이라면
			//PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)session, (LPOVERLAPPED)1);
		}

		//if (group->workerCount_ > 0)
		//{
		//	ResetEvent(group->event_);

		//	WaitForSingleObject(group->event_, INFINITE);
		//}

		group->OnGroupUpdate();

		group->tickController_.Update();
	}
}
