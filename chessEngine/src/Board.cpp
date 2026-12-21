#include "chess/Board.hpp"

Board::Board() : squares_{}
{
}

void Board::placePiece(std::unique_ptr<Piece> piece, const Position &position)
{
	if (!isValidPosition(position))
		throw std::out_of_range("Piece position must be within the board.");

	if (piece && piece->getType() == PieceType::KING)
	{
		const Position current = kings_[static_cast<size_t>(piece->getColor())];
		if (isValidPosition(current) && current != position)
			throw std::invalid_argument("A king of this color is already on the board.");
	}
	removePiece(position);
	if (piece && piece->getType() == PieceType::KING)
		kings_[static_cast<size_t>(piece->getColor())] = position;
	squares_[position.getX()][position.getY()].setPiece(std::move(piece));
}

bool Board::isValidPosition(const Position &position) const
{
	int x = position.getX();
	int y = position.getY();
	return (x >= 0 && x < 8 && y >= 0 && y < 8);
}

Position Board::kingPosition(Color color) const
{
	const Position position = kings_[static_cast<size_t>(color)];
	if (!isValidPosition(position))
		throw std::runtime_error("King not found on the board.");
	return position;
}

const Square *Board::operator[](size_t index) const
{
	if (index >= 8)
		throw std::out_of_range("Row index must be between 0 and 7.");
	return squares_[index];
}

std::unique_ptr<Piece> Board::removePiece(const Position &position)
{
	if (!isValidPosition(position))
		throw std::out_of_range("Piece position must be within the board.");

	Square *square = &squares_[position.getX()][position.getY()];
	auto piece = square->releasePiece();
	if (piece && piece->getType() == PieceType::KING)
		kings_[static_cast<size_t>(piece->getColor())] = Position(-1, -1);
	return piece;
}

void Board::initializeBoard()
{
	for (int i = 0; i < 8; ++i)
	{
		for (int j = 0; j < 8; ++j)
		{
			Color squareColor = ((i + j) % 2 == 0) ? Color::White : Color::Black;
			removePiece(Position(i, j));
			squares_[i][j].setColor(squareColor);
		}
	}
}
