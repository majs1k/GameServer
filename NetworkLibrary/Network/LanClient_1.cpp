#pragma comment(lib, "ws2_32.lib")
#pragma comment(lib, "winmm.lib")

#include <WS2tcpip.h>
#include "LanClient.h"
#include "../Utils/Packet.h"
#include "../Utils/Logger.h"
#include "../Utils/Profiler.h"
#include "../Utils/ConfigLoader.h"


LanClient::Session::Session()
{
	sendOverlapped_.type_ = IO_TYPE::SEND;
	recvOverlapped_.type_ = IO_TYPE::RECV;

	//recvPacket_ = packetPool_.Alloc();
}

LanClient::Session::~Session()
{
	//packetPool_.Free(recvPacket_);
}

void LanClient::Session::Initialize(uint64_t sessionId, std::string& ip, int port)
{
	//socket_ = socket;
	ip_ = ip;
	port_ = port;

	ioCount_ = 1;
	sendPending_ = false;

	recvQueue_.Clear();

	//Packet* packet = packetPool_.Alloc();
	//packet->Clear(sizeof(LAN_HEADER));
	//recvPacket_ = packet;
}

void LanClient::Session::Clear()
{
	while (1)
	{
		if (sendQueue_.empty())
			break;

		Packet* packet = sendQueue_.front();
		sendQueue_.pop();

		//delete p;
		packet->Free();
	}

	while (1)
	{
		if (sendPostQueue_.empty())
			break;

		Packet* packet = sendPostQueue_.front();
		sendPostQueue_.pop();

		//delete p;
		packet->Free();
	}
}

LanClient::LanClient()
{
	WSADATA wsa;

	if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0)
	{
		__debugbreak();
	}
}

LanClient::~LanClient()
{
	WSACleanup();
}

bool LanClient::Connect()
{
	iocp_ = CreateIoCompletionPort(INVALID_HANDLE_VALUE, NULL, 0, config.concurrentCount);

	for (int i = 0; i < config.workerCount; i++)
	{
		HANDLE hThread = (HANDLE)_beginthreadex(nullptr, 0, WorkerThread, this, 0, nullptr);
		workerThreads_.push_back(hThread);
	}

	SOCKET clientSocket = socket(PF_INET, SOCK_STREAM, 0);
	if (clientSocket == INVALID_SOCKET)
		wprintf(L"socket() error!");

	SOCKADDR_IN serverAddr;
	ZeroMemory(&serverAddr, sizeof(serverAddr));

	serverAddr.sin_family = AF_INET;
	serverAddr.sin_port = htons(config.port);
	InetPtonA(AF_INET, config.ip.c_str(), &serverAddr.sin_addr);

	if (connect(clientSocket, (SOCKADDR*)&serverAddr, sizeof(serverAddr)) == SOCKET_ERROR)
	{
		int error = WSAGetLastError();
		__debugbreak();
	}

	/// 논블로킹 옵션 (connect 후)
	u_long on = 1;
	if (ioctlsocket(clientSocket, FIONBIO, &on) == SOCKET_ERROR)
	{
		__debugbreak();
	}

	/// 링거 - closesocekt() 호출시 즉시 리턴, 연결 강제 종료
	// 서버 클라 둘다 설정
	LINGER lin;
	lin.l_onoff = 1;
	lin.l_linger = 0;
	setsockopt(clientSocket, SOL_SOCKET, SO_LINGER, (char*)&lin, sizeof(lin));

	session_ = new Session();
	session_->Initialize(0 ,config.ip ,config.port);
	session_->socket_ = clientSocket;

	CreateIoCompletionPort((HANDLE)session_->socket_, iocp_, (ULONG_PTR)session_, 0);
	OnConnect(0);
	RecvPost(session_);
	return true;
}

unsigned int __stdcall LanClient::WorkerThread(void* param)
{
	LanClient* server = (LanClient*)param;
	server->WorkerFunc();
	return 0;
}

void LanClient::WorkerFunc()
{
	DWORD numOfBytes;
	Session* session;
	OVERLAPPED* overlapped_;

	while (1)
	{
		//session = nullptr;
		//numOfBytes = 0;

		// GQCS 호출 반환시 overlapped 구조체 무조건 세팅
		BOOL ret = GetQueuedCompletionStatus(iocp_, &numOfBytes, reinterpret_cast<PULONG_PTR>(&session), &overlapped_, INFINITE);

		if (overlapped_ == nullptr && session == nullptr && numOfBytes == 0)
		{
			LOG("NETWORK", ELOG::SYSTEM_LEVEL, "worker thread stop");
			return;
		}

		if (!ret)
		{
			int error = GetLastError();

			// 실패한 IO (연결 끊김)
			// 완료 패킷을 꺼내서, 실패한 IO에 대한 정보를 매개변수에 저장함
			if (overlapped_ != nullptr)
			{
				// 64 상대가 연결을 끊었을때
				if (error == ERROR_NETNAME_DELETED)
				{
					ReleaseSession(session);
					continue;
				}

				// 995 overlapped io 중단
				// CancelIoEx() 호출시 등록된 io 취소되면선 반환
				if (error == WSA_OPERATION_ABORTED)
				{
					ReleaseSession(session);
					continue;
				}

				// 1236 내가 연결을 끊었을때
				// 세션 정리때 closesocket을 하므로 지금 구조에선 shutdown 호출시만 발생 가능
				//if (error == ERROR_CONNECTION_ABORTED)
				//{
				//	ReleaseSession(session);
				//	continue;
				//}

				// 121 tcp 재전송 최대 횟수 초과시
				//if (error == ERROR_SEM_TIMEOUT)
				//{
				//	ReleaseSession(session);
				//	continue;
				//}

				LOG("NETWORK", ELOG::ERROR_LEVEL, "recv thread GQCS() error=%d / id=0x%016llx", error, session->sessionId_);
				__debugbreak();
			}
			// 완료 패킷을 큐에서 제거 안함, 매개변수 값 의미 x
			else
			{
				if (error == WAIT_TIMEOUT)
				{
					__debugbreak();
				}

				// 735 CP 삭제시 스레드 종료
				if (error == ERROR_ABANDONED_WAIT_0)
					return;

				// GQCS 잘못 호출
				// 이 상황 배제
				__debugbreak();
				return;
			}
		}

		/// WSASend() 호출
		if (overlapped_ == nullptr)
		{
			SendPost(session);
			ReleaseSession(session);
			continue;
		}

		// 문법상 캐스팅 후 멤버 접근
		IO_TYPE type = reinterpret_cast<OverlappedEx*>(overlapped_)->type_;

		if (type == IO_TYPE::RECV)
		{
			// 상대가 closesocket()시 (rst x) 발생
			if (numOfBytes == 0)
			{
				//__debugbreak();
				ReleaseSession(session);
			}
			else
			{
				CompleteRecv(session, numOfBytes);
			}
		}
		else if (type == IO_TYPE::SEND)
		{
			CompleteSend(session, numOfBytes);
		}
		//else if (type == IO_TYPE::ACCEPT)
		//{
		//	/// Accept 완료 통지는 Completion Key로 listenSocket이 오므로 반드시 따로 처리
		//	Session* sess = reinterpret_cast<Session*>(overlapped_);

		//	CompleteAccept(sess);
		//}
	}
}
