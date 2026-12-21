#pragma once

#include "chess/Board.hpp"
#include "chess/GameState.hpp"
#include "chess/utils/Color.hpp"
#include "chess/Position.hpp"
#include "chess/StockfishEngine.hpp"
#include "chess/Move.hpp"
#include "chess/exceptions/InvalidMoveException.hpp"
#include "chess/exceptions/InvalidPositionException.hpp"
#include "chess/utils/ChessGameResult.hpp"
#include <deque>
#include <ostream>
#include <string>
#include <vector>

class Game
{
private:
	struct MoveHistoryEntry
	{
		Move move;
		GameState previousState;
	};

	Board board_;
	std::deque<MoveHistoryEntry> moveHistory_;

	GameState state_;
	std::string fen_;
	bool gameOver_;
	ChessGameResult result_;
	StockfishEngine stockfishEngine_;
	std::optional<Move> initialPawnMove_;
	const Move *previousMoveForRules() const;
	void updateResult();

public:
	Game(std::string fen = "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
	Game(const Game &other) = delete;
	Game &operator=(const Game &other) = delete;
	Game(Game &&other) = delete;
	Game &operator=(Game &&other) = delete;
	~Game() = default;

	Board &getBoard();
	const Board &getBoard() const;

	void FENToBoard(const std::string &fen);
	int getHalfMoveClock() const;
	long long fullMoveNumber() const { return state_.fullMoveNumber; }
	void startFromFen(const std::string &fen);

	StockfishEngine &getStockfishEngine() ;
	const std::string &getFEN() const;
	void printFEN(std::ostream &out) const;
	void printMoves(std::ostream &out) const;

	void startGame(bool startEngine = true);
	bool isPromotionMove(const Position &from, const Position &to) const;
	void makeMove(const Position &from, const Position &to, PieceType promotionType = PieceType::NONE);
	std::vector<Position> legalMovesFrom(const Position &from);
	bool isGameOver() const;
	ChessGameResult getResult() const;
	void undoMove();
	Color getCurrentTurn() const;
	const Move *getLastMove() const;
	bool canCastle(Color color, bool kingside) const;
};
