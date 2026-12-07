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

// HACK: 헤더 변경시 수정
#define SEND_SIZE				1000
#define RECV_SIZE				500

class Packet;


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
	// Group
	// ============================================================================
public:

	bool MoveGroup(uint64_t sessionId, Group* group)
	{
		/// TODO: 그룹 유효성 검사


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

		session->group_ = group;

		// 세션 보장용 카운트 감소
		ReleaseSession(session);
		return true;
	}

protected:

	void RegisterGroup(std::unique_ptr<Group> group)
	{
		groups_.push_back(std::move(group));
	}

private:

	static void FrameThread(NetServer* server)
	{
		server->FrameFunc();
	}

	void FrameFunc()
	{
		TickController tickController(20);

		while (!shutdown_)
		{
			for (auto& group : groups_)
			{
				if (group->CanFrameWork())
				{
					PostQueuedCompletionStatus(iocp_, 0, (ULONG_PTR)group.get(), (LPOVERLAPPED)GROUP_FRAME_WORK);
				}
			}

			//Sleep(1'000);
			tickController.Update();
		}
	}

	void GroupFrameWork(Group* group)
	{
		group->Lock();
		group->OnGroupFrame();
		group->Unlock();

		group->CompleteFrameWork();
	}

	std::vector<std::unique_ptr<Group>> groups_;
	std::thread frameThread_;
	constexpr static int GROUP_FRAME_WORK = 1;

	// ============================================================================
	// Session
	// ============================================================================
private:

	// 클라이언트 세션
	struct Session
	{
		OverlappedEx acceptOverlapped_;
		SOCKET socket_;
		uint64_t sessionId_;
		std::string ip_;
		int port_;
		uint64_t acceptTime_;
		uint64_t lastRecvTime_;

		LockFreeQueue<Packet*> sendQueue_;
		std::queue<Packet*> sendPostQueue_;

		RingBuffer recvQueue_{ RECV_SIZE };
		//Packet* recvPacket_;

		OverlappedEx sendOverlapped_;
		OverlappedEx recvOverlapped_;
		LONG ioCount_ = 0;
		LONG sendPending_;
		char acceptBuffer_[100];
		LONG disconnectFlag_;
		//std::recursive_mutex sessionLock_;

		Group* group_;

		Session();
		~Session();

		void Initialize(uint64_t sessionId, std::string& ip, int port);
		void Clear();
	};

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

	int acceptTimeoutMs;
	int recvTimeoutMs;

	void CheckAcceptTimeout();
	void CheckRecvTimeout();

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
	std::atomic<int> count_accept_timeout_ = 0;
	std::atomic<int> count_recv_timeout_ = 0;
	std::atomic<int> count_worker_ = 0;
	int64_t firstRecvTimeMax_ = 0;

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
