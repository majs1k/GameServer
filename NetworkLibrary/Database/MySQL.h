// -------------------------------------------------------------------
//
// 데이터베이스
//
// mysql c++ connector 라이브러리
// mysqlcppconn .lib .dll 필요
// 서버에 mysql 설치시 MS visual 재배포판 설치 필수
// 
// -------------------------------------------------------------------
#pragma once
#pragma comment(lib, "mysqlcppconn.lib")

#include <memory>
#include <string>

//#include "mysql_driver.h"
//#include "mysql_connection.h"
//#include "cppconn/connection.h"
//#include "cppconn/statement.h"
//#include "cppconn/prepared_statement.h"
//#include "cppconn/resultset.h"
//#include "cppconn/exception.h"

#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/mysql_driver.h"
#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/mysql_connection.h"
#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/cppconn/connection.h"
#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/cppconn/statement.h"
#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/cppconn/prepared_statement.h"
#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/cppconn/resultset.h"
#include "../../mysql-connector-c++-9.7.0-winx64/include/jdbc/cppconn/exception.h"

#include "../Utils/Config.h"


struct QueryResult
{
	// 선언 순서 중요!
	std::unique_ptr<sql::Statement> statement;
	std::unique_ptr<sql::ResultSet> result;
};

class MySQL
{
public:

	const std::string host_ = g_Config.GetString("MYSQL_HOST");
	const std::string user_ = g_Config.GetString("MYSQL_USER");
	const std::string password_ = g_Config.GetString("MYSQL_PASSWORD");
	const std::string schema_ = g_Config.GetString("MYSQL_SCHEMA");


	MySQL()
	{
		Connect();
	}

	~MySQL()
	{
		if (connection_)
		{
			connection_->close();
		}
	}

	MySQL(const MySQL&) = delete;
	MySQL& operator=(const MySQL&) = delete;

	void Connect()
	{
		try
		{
			/// 일반 모드
			//driver_ = sql::mysql::get_mysql_driver_instance();
			//connection_.reset(driver_->connect(host, user, password));
			//connection_->setSchema(schema);

			/// multi statement 모드
			driver_ = sql::mysql::get_mysql_driver_instance();
			sql::ConnectOptionsMap connectionProperties;

			connectionProperties["hostName"] = host_;
			connectionProperties["userName"] = user_;
			connectionProperties["password"] = password_;
			connectionProperties["schema"] = schema_;

			// 여러 SQL 문장을 하나의 문자열로 실행 허용
			connectionProperties["CLIENT_MULTI_STATEMENTS"] = true;

			connection_.reset(driver_->connect(connectionProperties));
		}
		catch (sql::SQLException& e)
		{
			std::cout << "DB Connect Error: " << e.what() << std::endl;
			__debugbreak();
		}
	}

	// INSERT, UPDATE, DELETE, CREATE 등의 쿼리 실행
	void Execute(const std::string& query)
	{
		try
		{
			std::unique_ptr<sql::Statement> statement(connection_->createStatement());

			statement->execute(query);
		}
		catch (sql::SQLException& e)
		{
			std::cout << "DB Execute Error: " << e.what() << std::endl;

			int errorCode = e.getErrorCode();

			// Lost connection
			if (errorCode == 2013)
			{
				Reconnect();
				return;
			}

			__debugbreak();
		}
	}

	void ExecuteMulti(const std::string& query)
	{
		try
		{
			std::unique_ptr<sql::Statement> statement(connection_->createStatement());

			bool hasResult = statement->execute(query);

			while (1)
			{
				if (hasResult)
				{
					std::unique_ptr<sql::ResultSet> result(statement->getResultSet());
				}
				else if (statement->getUpdateCount() == -1)
					break;

				hasResult = statement->getMoreResults();
			}
		}
		catch (sql::SQLException& e)
		{
			std::cout << "DB ExecuteMulti Error: " << e.what() << std::endl;

			int errorCode = e.getErrorCode();

			if (errorCode == 2013 || errorCode == 4031)
			{
				Reconnect();

				// 쿼리 실행하지 않고 리턴
				return;
			}

			__debugbreak();
		}
	}

	// SELECT 쿼리 실행
	QueryResult ExecuteQuery(const std::string& query)
	{
		QueryResult queryResult;

		for (int i = 0; i < 2; i++)
		{
			try
			{
				queryResult.statement.reset(connection_->createStatement());
				queryResult.result.reset(queryResult.statement->executeQuery(query));

				return queryResult;
			}
			catch (sql::SQLException& e)
			{
				std::cout << e.what() << std::endl;

				int errorCode = e.getErrorCode();

				// 2013 Lost connection to MySQL server during query
				// 쿼리 실행 중 MySQL 서버와의 연결이 예기치 않게 끊어졌을 때 발생
				// 4031 ER_CLIENT_INTERACTION_TIMEOUT
				// 클라이언트 세션이 유휴(idle) 상태로 너무 오래 방치되어 서버가 연결을 강제로 끊었을 때 발생
				if (errorCode == 2013 || errorCode == 4031)
				{
					Reconnect();

					// 기존 Statement, ResultSet 정리
					queryResult.statement.reset();
					queryResult.result.reset();

					// 재시도
					continue;
				}

				__debugbreak();
				return {};
			}
		}
	}

	bool IsConnected() const
	{
		return connection_ && connection_->isValid();
	}

	void Reconnect()
	{
		std::cout << "DB Reconnecting..." << std::endl;

		// 기존 연결 폐기
		connection_.reset();

		// 새 연결 생성
		Connect();
	}

private:
	sql::mysql::MySQL_Driver* driver_ = nullptr;
	std::unique_ptr<sql::Connection> connection_;
};


class MySQLTls
{
public:

	MySQL& LocalMySQL()
	{
		static thread_local MySQL mysql;
		return mysql;
	}

	void Execute(const std::string& query)
	{
		LocalMySQL().Execute(query);
	}

	void ExecuteMulti(const std::string& query)
	{
		LocalMySQL().ExecuteMulti(query);
	}

	QueryResult ExecuteQuery(const std::string& query)
	{
		return LocalMySQL().ExecuteQuery(query);
	}
};
