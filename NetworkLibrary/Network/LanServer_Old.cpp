
/// TODO: LanClient에 추가
void LanServer::SendPost(Session* session)
{
	if (InterlockedExchange(&session->sendPending_, 1) == 1)
	{
		return;
	}

	ZeroMemory(&session->sendOverlapped_.overlapped, sizeof(WSAOVERLAPPED));

	WSABUF wsaBuf[2];

	int retval;

	session->sessionLock_.lock();

	if (session->sendQueue_.UseSize() <= session->sendQueue_.DirectDequeueSize())
	{
		// buf 1개
		wsaBuf[0].buf = session->sendQueue_.GetFrontBufferPtr();
		wsaBuf[0].len = session->sendQueue_.UseSize();

		session->sessionLock_.unlock();

		InterlockedIncrement(&session->ioCount_);

		retval = WSASend(session->socket_, wsaBuf, 1, nullptr, 0, (WSAOVERLAPPED*)&(session->sendOverlapped_), NULL);
	}
	else
	{
		// buf 2개
		wsaBuf[0].buf = session->sendQueue_.GetFrontBufferPtr();
		wsaBuf[0].len = session->sendQueue_.DirectEnqueueSize();

		wsaBuf[1].buf = session->sendQueue_.GetBufferPtr();
		wsaBuf[1].len = session->sendQueue_.UseSize() - session->sendQueue_.DirectEnqueueSize();

		session->sessionLock_.unlock();

		InterlockedIncrement(&session->ioCount_);

		retval = WSASend(session->socket_, wsaBuf, 2, nullptr, 0, (WSAOVERLAPPED*)&(session->sendOverlapped_), NULL);
	}

	if (retval == SOCKET_ERROR)
	{
		int error = WSAGetLastError();

		if (error == ERROR_IO_PENDING)
			return;

		if (error == WSAECONNRESET || error == WSAECONNABORTED)
		{
			ReleaseSession(session);
			return;
		}

		LOG(L"WSASend() error: %d, iocount: %d", error, session->ioCount_);
		//__debugbreak();
		ReleaseSession(session);
		return;
	}
}

void LanServer::CompleteSend(Session* session, int numOfBytes)
{
	session->sendQueue_.MoveFront(numOfBytes);

	InterlockedExchange(&session->sendPending_, 0);

	session->sessionLock_.lock();

	int size = session->sendQueue_.UseSize();

	session->sessionLock_.unlock();

	if (size > 0)
	{
		SendPost(session);
	}

	ReleaseSession(session);
}
