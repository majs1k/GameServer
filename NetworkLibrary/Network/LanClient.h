#pragma once
#include <string>
#include <queue>
#include <WinSock2.h>
#include "../Utils/RingBuffer.h"
#include "../Utils/LockFreeQueue.h"

#define LANCLIENT_SEND_SIZE				10000
#define LANSERVER_RECV_SIZE				10000

class Packet;


class LanClient
{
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

	struct Session
	{
		SOCKET socket_;
		uint64_t sessionId_;
		std::string ip_;
		int port_;

		LockFreeQueue<Packet*> sendQueue_;
		std::queue<Packet*> sendPostQueue_;

		RingBuffer recvQueue_{ LANSERVER_RECV_SIZE };

		OverlappedEx sendOverlapped_;
		OverlappedEx recvOverlapped_;
		LONG ioCount_ = 0;
		LONG sendPending_;

		Session();
		~Session();

		void Initialize(uint64_t sessionId, std::string& ip, int port);
		void Clear();
	};

private:

	Session* session_;

public:

	LanClient();
	virtual ~LanClient();

	bool Connect(std::string ip, short port);
	bool Disconnect(uint64_t sessionId);
	bool SendPacket(uint64_t sessionId, Packet* packet);

protected:

	virtual void OnConnect(uint64_t sessionId) = 0;
	virtual void OnRelease(uint64_t sessionId) = 0;
	virtual void OnRecv(uint64_t sessionId, Packet* packet) = 0;

private:

	static unsigned int __stdcall WorkerThread(void* param);
	void WorkerFunc();

	HANDLE iocp_;
	std::vector<HANDLE> workerThreads_;

private:

	void RecvPost(Session* session);
	void CompleteRecv(Session* session, int numOfBytes);
	void SendPost(Session* session);
	void CompleteSend(Session* session, int numOfBytes);
	void ReleaseSession(Session* session);
};
