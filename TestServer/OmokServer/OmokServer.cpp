#include "OmokServer.h"
#include "Utils/Packet.h"
#include "Utils/Logger.h"
#include "Utils/TickController.h"

#include <Windows.h>


OmokServer::OmokServer()
{
	matchMaker_.Initialize(&roomManager_);

	g_RpcProxy->server_ = this;


	auto stmt = database_->Prepare(
		"CREATE TABLE IF NOT EXISTS players("
		"player_id INT AUTO_INCREMENT PRIMARY KEY,"
		"user_id INT NOT NULL UNIQUE,"
		"player_name VARCHAR(30) NOT NULL UNIQUE,"
		"money INT NOT NULL DEFAULT 10000,"
		"win INT NOT NULL DEFAULT 0,"
		"lose INT NOT NULL DEFAULT 0,"
		"rating INT NOT NULL DEFAULT 1000,"
		"profile_icon_id INT NOT NULL DEFAULT 0"
		");");

	stmt->execute();
}

