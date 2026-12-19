#include "RpcModule.h"
#include "Network/NetServer.h"
//#include "Network_Lock/NetServer_Lock.h"
#include "Utils/CommonUtility.h"

Email::Email(const std::string& email)
{
	std::wstring ws = StringToWString(email);

	wcscpy_s(email_, 20, ws.c_str());
}

Nickname::Nickname(const std::string& nickname)
{
	std::wstring ws = StringToWString(nickname);

	wcscpy_s(nickname_, 20, ws.c_str());
}

IpAddress::IpAddress(const std::string& ipAddress)
{
	std::wstring ws = StringToWString(ipAddress);

	wcscpy_s(ipAddress_, 16, ws.c_str());
}


// 컨텐츠 구조체들의 패킷 전역 오버로딩을 포함해야 해서 무조건 cpp파일이 나올수 밖에 없음
#include "RPC/RpcProxy.cpp"
#include "RPC/RpcStub.cpp"
#include "RPC/RpcDispatcher.cpp"
