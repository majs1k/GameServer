#include "Database/MySQL.h"
#include "Utils/ConfigLoader.h"

#define CONFIG_FILENAME			L"LoginConfig.json"

int main()
{
	ConfigLoader::Instance().Load(CONFIG_FILENAME);

	MySQLTls mysql;

	std::string query;

	mysql.Execute(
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

	query =
		"INSERT INTO users (user_id, email, nickname) VALUES ";

	for (int idx = 1; idx <= 100'000; idx++)
	{
		if (idx > 1)
			query += ", ";

		query += "("
			+ std::to_string(idx)
			+ ", 'ID_" + std::to_string(idx)
			+ "', 'NICK_" + std::to_string(idx)
			+ "')";
	}

	mysql.Execute(query);

	printf("complete!");
}
