#include "LoginServer.h"
#include "RPC/RpcProxy.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"
#include "Utils/CommonUtility.h"

#include <chrono>

using namespace std::chrono;


bool LoginServer::CS_LOGIN_REQ_LOGIN(uint64_t sessionId, int64_t userId, SessionKey& sessionKey)
{
	// TODO: DB 접근 시간 측정

	auto startTime = steady_clock::now();

	count_loginWait_++;

	/// + 특정 플랫폼 API로 조회 -> 인증 성공 -> 세션키 발급(sessionKey)

	Email email;
	Nickname nickname;

	/// ip와 port를 보내주는건 더미 특징
	IpAddress gameServerIpAddress = (IpAddress)u8"1.2.3.4";
	unsigned short gameServerPORT = 1234;

	std::string chatServerIp;
	std::string remoteIp = GetSessionIp(sessionId);

	if (remoteIp == "127.0.0.1")
	{
		chatServerIp = u8"127.0.0.1";
	}
	else if (remoteIp == "10.0.1.2")
	{
		chatServerIp = u8"10.0.1.1";
	}
	else if (remoteIp == "10.0.2.2")
	{
		chatServerIp = u8"10.0.2.1";
	}

	IpAddress chatServerIpAddress = chatServerIp;
	unsigned short chatServerPORT = 12001;

	/// userId로 테이블 조회
	auto query = mysql_.ExecuteQuery(
		"SELECT email, nickname FROM users WHERE user_id = "
		+ std::to_string(userId)
	);

	/// 조회 결과 없음
	if (!query.result->next())
	{
		proxy_.SC_LOGIN_RES_LOGIN(sessionId, 0, en_PACKET_CS_LOGIN_RES_LOGIN::dfLOGIN_STATUS_FAIL, email, nickname,
			gameServerIpAddress, gameServerPORT, chatServerIpAddress, chatServerPORT);

		Disconnect(sessionId);

		LOG("LOGINSERVER", ELOG::SYSTEM_LEVEL, "select fail / userId=%d ", userId);

		return true;
	}

	/// 세션 저장 EX 60초
	/// 만약 RDB라면, UPDATE 실패시 상태가 1이라면 0으로 바꿔야만함
	/// 값 1 -> 로그인 서버 로그인 성공
	/// 값 2 -> 게임 서버 로그인 성공
	/// 값 x -> 접속중 x
	//bool success = redis_.Set("session:" + std::to_string(userId), "1", true, 60);

	///// 중복 로그인
	//if (!success)
	//{
	//	proxy_.SC_LOGIN_RES_LOGIN(sessionId, 0, en_PACKET_CS_LOGIN_RES_LOGIN::dfLOGIN_STATUS_GAME, email, nickname,
	//		gameServerIpAddress, gameServerPORT, chatServerIpAddress, chatServerPORT);

	//	/// + 게임 서버로 알림

	//	return true;
	//}

	/// 토큰 저장 EX 120초
	redis_.Set("token:" + std::to_string(userId), sessionKey.sessionKey_, false, 120);

	/// email, nickname -> std::string -> utf-16 (복사 생성자)
	email = query.result->getString("email").asStdString();
	nickname = query.result->getString("nickname").asStdString();

	//mysql_.Execute(
	//	"UPDATE users SET last_login_at = CURRENT_TIMESTAMP WHERE user_id = " + std::to_string(userId)
	//);

	/// lvalue가 와야함
	/// 로그인 응답
	proxy_.SC_LOGIN_RES_LOGIN(sessionId, userId, (unsigned char)en_PACKET_CS_LOGIN_RES_LOGIN::dfLOGIN_STATUS_OK, email, nickname,
		gameServerIpAddress, gameServerPORT, chatServerIpAddress, chatServerPORT);

	count_loginWait_--;

	auto endTime = steady_clock::now();

	double elapsedMs =
		duration<double, std::milli>(endTime - startTime).count();

	loginMutex_.lock();

	loginTotal_ += elapsedMs;
	loginCount_++;

	loginMin_ = min(loginMin_, elapsedMs);
	loginMax_ = max(loginMax_, elapsedMs);

	loginMutex_.unlock();

	return true;
}
