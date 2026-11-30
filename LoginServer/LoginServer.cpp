#include "LoginServer.h"
#include "RpcModule.h"
#include "Utils/Logger.h"
#include "Utils/Profiler.h"


LoginServer::LoginServer()
{
	proxy_.owner_ = this;
	dispatcher_.stub_ = this;

	CreateTable();
}

LoginServer::~LoginServer()
{
}

bool LoginServer::OnConnectionRequest(const std::string& ip, int port)
{
	return true;
}

void LoginServer::OnAccept(uint64_t sessionId)
{
}

void LoginServer::OnRelease(uint64_t sessionId)
{
}

void LoginServer::OnRecv(uint64_t sessionId, Packet* packet)
{
}

void LoginServer::Monitoring()
{
	int tps_accept = tps_accept_.exchange(0);
	int tps_logic = tps_logic_.exchange(0);
	int tps_recv = tps_recv_.exchange(0);
	int tps_send = tps_send_.exchange(0);

	printf("-------------------------\n");
	printf("        Login SERVER\n");
	printf("-------------------------\n");

	printf("%14s : %8d\n\n", "Session", sessionCount_.load());

	printf("%14s : %8d\n", "Accept", count_accept_.load());
	printf("%14s : %8d\n", "Discon", count_disconnect_.load());
	printf("%14s : %8d\n", "Timeout", count_timeout_.load());
	printf("%14s : %8d / %2d\n", "Worker", count_worker_.load(), workerMax_);

	printf("%14s : %8d\n", "Accept TPS", tps_accept);
	printf("%14s : %8d\n", "Update TPS", tps_logic);
	printf("%14s : %8d\n", "Recv TPS", tps_recv);
	printf("%14s : %8d\n\n", "Send TPS", tps_send);

	printf("%14s : %8d\n\n", "Packet Pool", packetPool_.Capacity());
}

void LoginServer::CreateTable()
{
	//mysql_.Execute(
	//	"DROP TABLE users;"
	//);

	mysql_.Execute(
		"CREATE TABLE IF NOT EXISTS users ("
		"user_id BIGINT PRIMARY KEY,"
		"email VARCHAR(100) NOT NULL UNIQUE,"
		"nickname VARCHAR(100) NOT NULL UNIQUE,"
		"created_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP,"
		"updated_at TIMESTAMP DEFAULT CURRENT_TIMESTAMP "
		"ON UPDATE CURRENT_TIMESTAMP,"
		"last_login_at TIMESTAMP"
		")"
	);
}
