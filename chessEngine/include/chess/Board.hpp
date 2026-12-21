#pragma once

#include "chess/Square.hpp"
#include "chess/Position.hpp"
#include <stdexcept>

#include "pieces/Bishop.hpp"
#include "pieces/King.hpp"
#include "pieces/Knight.hpp"
#include "pieces/Pawn.hpp"
#include "pieces/Queen.hpp"
#include "pieces/Rook.hpp"
#include <memory>

class Board
{
private:
	Square squares_[8][8];
	Position kings_[2] = {Position(-1, -1), Position(-1, -1)};
	void printPieceTypes(const Position &position) const;

public:
	Board();
	Board(const Board &other) = delete;
	Board &operator=(const Board &other) = delete;
	Board(Board &&other) = delete;
	Board &operator=(Board &&other) = delete;
	~Board() = default;
	Position kingPosition(Color color) const;
	const Square *operator[](size_t index) const;

	void placePiece(std::unique_ptr<Piece> piece, const Position &position);
	std::unique_ptr<Piece> removePiece(const Position &position);
	bool isValidPosition(const Position &position) const;
	void initializeBoard();
};
