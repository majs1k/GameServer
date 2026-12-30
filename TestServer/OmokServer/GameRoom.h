#pragma once
#include <vector>	

#include "RpcModule.h"
#include "Player.h"
#include "OmokGame.h"
#include "Utils/TickController.h"



// 추후 수정: 방은 방의 역할만 하면 되지 게임 로직의 역할까지 하면 안됨...
// 또한 네트워크 로직은 rpc 핸들러로 들어가면됨. 방 클래스는 방의 역할만..
class GameRoom
{
private:

	// 0 - balck / 1- white
	std::vector<Player*> players_;

	OmokGame omokGame_{};

public:

	void StartGame(Player* p1, Player* p2)
	{
		players_.push_back(p1);
		players_.push_back(p2);

		p1->gameRoom_ = this;
		p1->state_ = PLAYER_STATE::GAMEROOM;

		// 흑인지 백인지 정보 전달 추가
		g_RpcProxy.ResStartMatch(blackPlayer_->sessionId_, STONE::BLACK, whiteInfo);
		g_RpcProxy.ResStartMatch(whitePlayer_->sessionId_, STONE::WHITE, blackInfo);
	}

	void PlaceStone(Player* player, int row, int col)
	{
		if (player == nullptr)
			return;

		// 해당 플레이어의 턴인지 확인
		if (!IsMyTurn(player))
			return;

		if (!omokGame_.PlaceStone(row, col))
			return;

		g_RpcProxy.ResPlaceStone(blackPlayer_->sessionId_, row, col);
		g_RpcProxy.ResPlaceStone(whitePlayer_->sessionId_, row, col);

		if (omokGame_.IsGameOver())
		{
			EndGame(player);
		}
	}

	bool LeaveRoom(Player* player)
	{
		if (player == nullptr)
			return false;

		if (!omokGame_.IsGameOver())
		{
			// 나간 상대를 패배로 결과 처리
			EndGame(GetOpponentPlayer(player));
		}

		if (playerCount_ <= 0)
		{
			// 두 명 다 나간 경우 방 삭제
			return true;
		}

		return false;
	}

private:

	void EndGame(Player* winner)
	{
		Player* loser = GetOpponentPlayer(winner);

		winner->money_ += 1000;
		winner->win_++;
		winner->rating_ += 10;

		loser->lose_++;
		loser->rating_ -= 10;

		// 승패 결과 패킷 보내기
		g_RpcProxy.ResGameResult(winner->sessionId_, omokGame_.GetWinner(), winner->rating_, loser->rating_, winner->money_);
		g_RpcProxy.ResGameResult(loser->sessionId_, omokGame_.GetWinner(), loser->rating_, winner->rating_, loser->money_);

		// 승패 결과 db 저장
		g_DbProxy.ReqGameResultDB(0, winner->playerId_, loser->playerId_);

		return;
	}
};


class GameRoomManager
{
private:

	std::vector<GameRoom*> rooms_;

public:

	GameRoom* CreateRoom(Player* player1, Player* player2)
	{
		GameRoom* room = new GameRoom();

		room->StartGame();

		rooms_.push_back(room);

		return room;
	}

	void RemoveRoom(GameRoom* room)
	{
		rooms_.erase(room);
	}
};
