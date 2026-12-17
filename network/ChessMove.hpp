#pragma once

#include "chess/Game.hpp"
#include "chess/utils/ChessUtils.hpp"

#include <stdexcept>
#include <string>

namespace Protocol
{
	// Both server and client apply the same coordinate notation and chess rules.
	inline void applyMove(Game &game, const std::string &move)
	{
		if (move.size() != 4 && move.size() != 5)
			throw std::invalid_argument("Use e2e4 or a7a8q for promotion");
		const Position from(move.substr(0, 2));
		const Position to(move.substr(2, 2));
		const bool promotion = game.isPromotionMove(from, to);
		if (promotion != (move.size() == 5))
			throw std::invalid_argument("Add q, r, b, or n only for a pawn promotion");

		PieceType piece = PieceType::NONE;
		if (promotion)
		{
			piece = ChessFenUtils::charToPieceType(move[4]);
			if (piece != PieceType::QUEEN && piece != PieceType::ROOK &&
				piece != PieceType::BISHOP && piece != PieceType::KNIGHT)
				throw std::invalid_argument("Promotion must be q, r, b, or n");
		}
		game.makeMove(from, to, piece);
	}
}
