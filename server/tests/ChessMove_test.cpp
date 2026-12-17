#include "network/ChessMove.hpp"

#include <iostream>
#include <stdexcept>

int main()
{
	try
	{
		const std::string fen = "7k/P7/8/8/8/8/8/7K w - - 0 1";
		for (char symbol : std::string("qrbnQRBN"))
		{
			Game game;
			game.FENToBoard(fen);
			Protocol::applyMove(game, std::string("a7a8") + symbol);
			const Piece *piece = game.getBoard()[0][0].getPiece();
			if (piece == nullptr || piece->getType() != ChessFenUtils::charToPieceType(symbol) ||
				piece->getColor() != Color::White || game.getCurrentTurn() != Color::Black)
				throw std::runtime_error("Promotion did not apply the selected piece");
		}
		for (const char *move : {"a7a8k", "a7a8K", "a7a8p", "a7a8P", "a7a8x", "a7a8"})
		{
			Game game;
			game.FENToBoard(fen);
			bool rejected = false;
			try
			{
				Protocol::applyMove(game, move);
			}
			catch (const std::invalid_argument &)
			{
				rejected = true;
			}
			if (!rejected || game.getFEN() != fen || game.getCurrentTurn() != Color::White)
				throw std::runtime_error("Invalid promotion was accepted or changed the game");
		}
		std::cout << "PASS: promotion uses existing piece conversion and rejects invalid choices\n";
		return 0;
	}
	catch (const std::exception &error)
	{
		std::cerr << "FAIL: " << error.what() << '\n';
		return 1;
	}
}
