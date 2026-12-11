#pragma once
#include <string>
#include <vector>
#include <queue>
#include <unordered_map>
#include <mutex>
#include <thread>
#include <atomic>
#include <WinSock2.h>
#include <mswsock.h>

#include "../Utils/RingBuffer.h"
#include "../Utils/MemoryPoolTls.h"
#include "../Utils/LockFreeStack.h"
#include "../Utils/LockFreeQueue.h"
#include "../Utils/Group.h"
#include "../Rpc/RpcDispatcher.h"
// TODO: 제거
#include "../Utils/TickController.h"
#include "../Utils/Packet.h"

// HACK: 헤더 변경시 수정
#define NETSERVER_SEND_SIZE				1000
#define NETSERVER_RECV_SIZE				1000

class Packet;
class Message;


enum IO_TYPE
{
	SEND = 0,
	RECV = 1,
	ACCEPT = 2,
};

struct OverlappedEx
{
	WSAOVERLAPPED overlapped_;
	IO_TYPE type_;
};

struct GroupMessage
{
	Packet* packet_;
	unsigned short protocol_;
	unsigned short type_;

	void Initialize(Packet* packet, unsigned short protocol, unsigned short type = 0)
	{
		packet_ = packet;
		protocol_ = protocol;
		type_ = type;
	}
};

// 클라이언트 세션
struct Session
{
	OverlappedEx acceptOverlapped_;
	SOCKET socket_;
	uint64_t sessionId_;
	std::string ip_;
	int port_;
	uint64_t lastRecvTime_;

	LockFreeQueue<Packet*> sendQueue_;
	std::queue<Packet*> sendPostQueue_;

	RingBuffer recvQueue_{ NETSERVER_RECV_SIZE };
	//Packet* recvPacket_;

	OverlappedEx sendOverlapped_;
	OverlappedEx recvOverlapped_;
	LONG ioCount_ = 0;
	LONG sendPending_;
	char acceptBuffer_[100];
	LONG disconnectFlag_;
	//std::recursive_mutex sessionLock_;

	Group* group_ = nullptr;
	Group* targetGroup_ = nullptr;

	LockFreeQueue<GroupMessage*> messageQueue_;


	Session();
	~Session();

	void Initialize(uint64_t sessionId, std::string& ip, int port);
	void Clear();
};


class NetServer
{
public:

	NetServer();
	virtual ~NetServer();

	bool Start(std::string ip, int port, int sessionMax, int concurrentMax, int workerMax);
	void Stop();
	bool Disconnect(uint64_t sessionId);
	bool SendPacket(uint64_t sessionId, Packet* packet);

protected:

	virtual bool OnConnectionRequest(const std::string& ip, int port) = 0;
	virtual void OnAccept(uint64_t sessionId) = 0;
	virtual void OnRelease(uint64_t sessionId) = 0;
	virtual void OnRecv(uint64_t sessionId, Packet* packet) = 0;

	bool shutdown_ = false;

	// ============================================================================
	// IOCP
	// ============================================================================
private:

private:

	static unsigned int __stdcall WorkerThread(void* param);
	void WorkerFunc();

	static void AcceptThread(NetServer* server);
	void AcceptFunc();
	void CompleteAccept(SOCKET socket);

	HANDLE iocp_;
	std::vector<HANDLE> workerThreads_;

	std::thread hAcceptThread_;
	SOCKET listenSocket_;
	std::string serverIp_;
	int serverPort_;

protected:

	int concurrentMax_;
	int workerMax_;

	// ============================================================================
	// Session
	// ============================================================================
private:

	uint64_t GetSessionId(uint64_t sessionId);
	int GetSessionIndex(uint64_t sessionId);

private:

	//std::unordered_map<__int64, Session*> sessionMap_;
	//std::recursive_mutex sessionMapLock_;
	std::vector<Session*> sessions_;
	LockFreeStack<int> sessionIndexPool_;
	std::atomic<uint64_t> idSeed_ = 0;

	constexpr static uint64_t SESSION_ID_MASK = 0x0000ffffffffffff;
	constexpr static uint64_t SESSION_INDEX_MASK = 0xffff000000000000;
	constexpr static int SESSION_INDEX_SHIFT = 48;
	constexpr static int RELEASE_MASK = 0x00010000;

	void CheckRecvTimeout();

	int recvTimeoutMs;

protected:

	std::atomic<int> sessionCount_ = 0;
	int sessionMax_;

	// ============================================================================
	// AcceptEx
	// ============================================================================
private:

	void AcceptPost(Session* session);
	void CompleteAccept(Session* session);

	LPFN_ACCEPTEX lpfnAcceptEx_;

	// ============================================================================
	// Network
	// ============================================================================
private:

	void RecvPost(Session* session);
	void CompleteRecv(Session* session, int numOfBytes);
	void SendPost(Session* session);
	void CompleteSend(Session* session, int numOfBytes);
	void ReleaseSession(Session* session);

protected:

	RpcDispatcher rpcDispatcher_;

	// ============================================================================
	// Scheduler
	// ============================================================================
private:

	static void SchedulerThread(NetServer* server);
	virtual void Monitoring() = 0;

	std::thread schedulerThread_;

	// ============================================================================
	// Counter
	// ============================================================================
protected:

	std::atomic<int> tps_accept_ = 0;
	std::atomic<int> tps_recv_ = 0;
	std::atomic<int> tps_send_ = 0;
	std::atomic<int> count_accept_ = 0;
	std::atomic<int> count_disconnect_ = 0;
	std::atomic<int> count_recv_timeout_ = 0;
	std::atomic<int> count_worker_ = 0;


	// ============================================================================
	// Group
	// ============================================================================
private:

	std::vector<std::thread> groupThread_;
	MemoryPoolTls<GroupMessage> groupMessagePool_;

public:

	bool MoveGroup(uint64_t sessionId, Group* targetGroup)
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

	void RegisterGroup(Group* group)
	{
		groupThread_.push_back(std::thread(GroupThread, this, group));
	}

private:

	static void GroupThread(NetServer* server, Group* group)
	{
		server->GroupFunc(group);
	}

	void GroupFunc(Group* group)
	{
		while (!shutdown_)
		{
			for (auto& session : sessions_)
			{
				if (session->group_ != group)
					continue;
				
				/// 세션의 그룹이 있으면, 그룹 정리 모두 완료후 세션이 반환되므로 동기화 걱정 x
				ProcessGroupMessageQueue(session, group);
			}

			group->OnGroupUpdate();

			group->tickController_.Update();
		}
	}

	void ProcessGroupMessageQueue(Session* session, Group* group)
	{
		while (1)
		{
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

	enum GROUP_PROTOCOL
	{
		GROUP_NETWORK_PACKET = 0,
		GROUP_JOIN = 1,
		GROUP_LEAVE = 2,
		GROUP_RELEASE = 3,
	};

	void ProcessGroupPacket(Session* session, Packet* packet, unsigned short protocol, unsigned short type, Group* group)
	{
		bool success = true;

		switch (protocol)
		{
		case GROUP_NETWORK_PACKET:

			success = group->groupDispatcher_.DispatchPacket(session->sessionId_, packet, type);
			break;

		case GROUP_JOIN:

			group->count_join_++;
			success = group->OnGroupJoin(session->sessionId_);
			break;

		case GROUP_LEAVE:

			group->count_leave_++;
			/// 여기서 무조건 해야지 변경된 그룹에서 세션 메세지큐 처리 가능
			session->group_ = session->targetGroup_;
			session->targetGroup_ = nullptr;
			success = group->OnGroupLeave(session->sessionId_);
			break;

		case GROUP_RELEASE:
		{
			group->count_release_++;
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

	// ============================================================================
	// Debugging
	// ============================================================================
public:

	// 채팅 서버 더미는 연결 종료 전 = 한글자 채팅 보냄
	//std::unordered_map<uint64_t, int> debuggingMap_;
	//std::mutex debuggingLock_;

	// 안전하지 않은 로그인 서버 더미용 함수
	std::string GetSessionIp(uint64_t sessionId);
};
