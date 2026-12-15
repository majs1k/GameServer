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
#include "../Utils/LockQueue.h"
#include "../Utils/SPSCQueue.h"
#include "../Rpc/RpcDispatcher.h"

// HACK: 헤더 변경시 수정
#define NETSERVER_SEND_SIZE				6000
#define NETSERVER_RECV_SIZE				3000

class Packet;
class Group;


class NetServer
{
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

	class GroupMessage;

	// 클라이언트 세션
	struct Session
	{
		//OverlappedEx acceptOverlapped_;
		SOCKET socket_;
		uint64_t sessionId_;
		std::string ip_;
		int port_;
		uint64_t lastRecvTime_;

		//RingBuffer sendQueue_{ NETSERVER_SEND_SIZE };
		LockFreeQueue<Packet*> sendQueue_;
		std::queue<Packet*> sendPostQueue_;

		RingBuffer recvQueue_{ NETSERVER_RECV_SIZE };
		//Packet* recvPacket_;

		OverlappedEx sendOverlapped_;
		OverlappedEx recvOverlapped_;
		LONG ioCount_ = 0;
		LONG sendPending_;
		//char acceptBuffer_[100];
		LONG disconnectFlag_;
		//std::recursive_mutex sessionLock_;

		Group* group_ = nullptr;
		Group* targetGroup_ = nullptr;

		//LockFreeQueue<GroupMessage*> messageQueue_;
		//LockQueue<GroupMessage*> messageQueue_;
		SPSCQueue<GroupMessage*> messageQueue_;

		Session();
		~Session();

		void Initialize(uint64_t sessionId, std::string& ip, int port);
		void Clear();
	};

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


private:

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
	std::atomic<int> count_session_message_ = 0;

	// ============================================================================
	// Group
	// ============================================================================
public:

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

	enum GROUP_PROTOCOL
	{
		GROUP_NETWORK_PACKET = 0,
		GROUP_JOIN = 1,
		GROUP_LEAVE = 2,
		GROUP_RELEASE = 3,
	};

	bool MoveGroup(uint64_t sessionId, Group* targetGroup);
	void RegisterGroup(Group* group);

private:

	static void GroupThread(NetServer* server, Group* group);
	void GroupFunc(Group* group);
	void ProcessGroupMessageQueue(Session* session, Group* group);
	void ProcessGroupPacket(Session* session, Packet* packet, unsigned short protocol, unsigned short type, Group* group);

protected:

	//std::vector<std::thread> groupThread_;
	MemoryPoolTls<GroupMessage> groupMessagePool_;

private:

	std::mutex mutex_;
	std::condition_variable cv_;

	bool signaled_ = false;

	void Notify()
	{
		{
			std::lock_guard<std::mutex> lock(mutex_);
			signaled_ = true;
		}

		cv_.notify_all();
	}

	void Wait()
	{
		std::unique_lock<std::mutex> lock(mutex_);

		cv_.wait(lock, [this]()
			{
				return signaled_;
			});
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
