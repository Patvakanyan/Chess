#pragma once

#include "chess/Position.hpp"
#include "chess/Board.hpp"
#include "chess/Square.hpp"
#include "chess/exceptions/InvalidMoveException.hpp"
#include "chess/exceptions/EmptySquareException.hpp"
#include "chess/Piece.hpp"
#include "chess/utils/EnumPiece.hpp"
#include "chess/utils/ChessUtils.hpp"

class Move
{
private:
	Position from_;
	Position to_;
	PieceType pieceType_;

	PieceType capturedPieceType_;

	size_t capturedPieceHasMoved_;
	Position capturedPosition_;
	CustomMoveType customMoveType_ = CustomMoveType::NONE;
	PieceType promotionType_ = PieceType::NONE;

	size_t movingPieceHasMoved_;

	int previousHalfMoveClock_;

private:
	void setPieceType(Piece *piece);
	void prepareMove(const Board &board, Piece *pieceToMove);
	void executeMove(Board &board, PieceType promotionType);

public:
	Move();
	static Move precedingPawnMove(const Position &target, Color sideToMove);
	Move(const Position &from, const Position &to,
		 PieceType promotionType = PieceType::NONE);

	void makeMove(Board &board, const Move *lastMove = nullptr, PieceType promotionType = PieceType::NONE);

	const Position &getFrom() const;
	const Position &getTo() const;
	PieceType getPromotionType() const;

	void undoMove(Board &board) const;

	PieceType getCapturedPieceType() const;
	size_t getCapturedPieceHasMoved() const;
	const Position &getCapturedPosition() const;
	int getPreviousHalfMoveClock() const;
	CustomMoveType getCustomMoveType() const;
	void setPreviousHalfMoveClock(int halfMoveClock);

	PieceType getPieceType() const;
	std::string toString() const;
	void setFrom(const Position &from);
	void setTo(const Position &to);
};
