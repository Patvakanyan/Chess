#include "chess/utils/ChessUtils.hpp"

#include <algorithm>

namespace ChessFenUtils
{

	std::string getCastlingRights(const GameState &state)
	{
		std::string rights;
		if (state.castling.whiteKingside)
			rights += 'K';
		if (state.castling.whiteQueenside)
			rights += 'Q';
		if (state.castling.blackKingside)
			rights += 'k';
		if (state.castling.blackQueenside)
			rights += 'q';

		return rights.empty() ? "-" : rights;
	}

	PieceType charToPieceType(char c)
	{
		switch (std::tolower(static_cast<unsigned char>(c)))
		{
		case 'p':
			return PieceType::PAWN;
		case 'r':
			return PieceType::ROOK;
		case 'n':
			return PieceType::KNIGHT;
		case 'b':
			return PieceType::BISHOP;
		case 'q':
			return PieceType::QUEEN;
		case 'k':
			return PieceType::KING;
		default:
			throw std::invalid_argument("Invalid piece character: " + std::string(1, c));
		}
	}

	Layout parse(const std::string &fen, GameState &state)
	{
		std::istringstream fenStream(fen);
		std::string boardPart, turnPart, castlingPart, enPassantPart, halfMoveClockPart, fullMoveNumberPart;

		if (!(fenStream >> boardPart >> turnPart >> castlingPart >> enPassantPart >> halfMoveClockPart >> fullMoveNumberPart))
		{
			throw std::invalid_argument("Invalid FEN string: " + fen);
		}

		std::string extra;
		if (fenStream >> extra || (turnPart != "w" && turnPart != "b"))
			throw std::invalid_argument("Expected six FEN fields and a side of w or b.");
		if (castlingPart != "-")
			for (char c : castlingPart)
				if (std::string("KQkq").find(c) == std::string::npos || castlingPart.find(c) != castlingPart.rfind(c))
					throw std::invalid_argument("Invalid castling rights.");
		Layout layout{};
		state.castling.whiteKingside = castlingPart.find('K') != std::string::npos;
		state.castling.whiteQueenside = castlingPart.find('Q') != std::string::npos;
		state.castling.blackKingside = castlingPart.find('k') != std::string::npos;
		state.castling.blackQueenside = castlingPart.find('q') != std::string::npos;

		size_t row = 0;
		size_t col = 0;
		bool previousDigit = false;
		for (char c : boardPart)
		{
			if (c == '/')
			{
				if (col != 8 || row >= 7)
					throw std::invalid_argument("Each of the eight ranks must contain eight squares.");
				++row;
				col = 0;
			}
			else if (c >= '1' && c <= '8')
			{
				if (previousDigit)
					throw std::invalid_argument("Use a single digit for consecutive empty squares.");
				col += c - '0';
			}
			else
			{
				if (col >= 8)
					throw std::invalid_argument("Too many squares in rank.");
				charToPieceType(c);
				layout[row][col] = c;
				++col;
			}
			previousDigit = c >= '1' && c <= '8';
		}

		if (row != 7 || col != 8)
			throw std::invalid_argument("Expected eight ranks of eight squares.");
		if (halfMoveClockPart.find_first_not_of("0123456789") != std::string::npos ||
			fullMoveNumberPart.find_first_not_of("0123456789") != std::string::npos)
			throw std::invalid_argument("Move counters must be whole numbers.");
		state.turn = (turnPart == "w") ? Color::White : Color::Black;

		int halfMoveClock = 0;
		int fullMoveNumber = 0;
		try
		{
			halfMoveClock = std::stoi(halfMoveClockPart);
			fullMoveNumber = std::stoi(fullMoveNumberPart);
		}
		catch (const std::out_of_range &)
		{
			throw std::invalid_argument("Move counter exceeds the supported range.");
		}
		state.halfMoveClock = halfMoveClock;
		if (fullMoveNumber < 1)
			throw std::invalid_argument("Fullmove number must be positive.");
		state.fullMoveNumber = fullMoveNumber;
		if (enPassantPart == "-")
			state.enPassantTarget.reset();
		else if (enPassantPart.size() == 2 && enPassantPart[0] >= 'a' && enPassantPart[0] <= 'h' &&
				 enPassantPart[1] >= '1' && enPassantPart[1] <= '8')
			state.enPassantTarget = Position(8 - (enPassantPart[1] - '0'), enPassantPart[0] - 'a');
		else
			throw std::invalid_argument("Invalid en passant square in FEN: " + enPassantPart);
		return layout;
	}

	std::string boardToFEN(const Board &board, const GameState &state)
	{
		Layout layout{};
		for (int row = 0; row < 8; ++row)
			for (int col = 0; col < 8; ++col)
				if (const Piece *piece = board[row][col].getPiece())
				{
					char c = pieceTypeToChar(piece->getType());
					layout[row][col] = piece->getColor() == Color::White ? c : std::tolower(c);
				}
		return format(layout, state);
	}

	void FENToBoard(const std::string &fen, Board &board, GameState &state)
	{
		const Layout layout = parse(fen, state);
		board.initializeBoard();
		for (int row = 0; row < 8; ++row)
			for (int col = 0; col < 8; ++col)
				if (char c = layout[row][col])
					board.placePiece(ChessPieceFactory::createPiece(charToPieceType(c),
						std::isupper(c) ? Color::White : Color::Black), Position(row, col));
	}

	namespace
	{
		void validateCastlingRights(const Board &board, Color color, const CastlingRights &rights)
		{
			const Position king = board.kingPosition(color);
			const bool white = color == Color::White;
			const int homeRow = white ? 7 : 0;
			const bool kingside = white ? rights.whiteKingside : rights.blackKingside;
			const bool queenside = white ? rights.whiteQueenside : rights.blackQueenside;

			auto hasRook = [&](int column)
			{
				const Piece *rook = board[homeRow][column].getPiece();
				return rook && rook->getColor() == color && rook->getType() == PieceType::ROOK;
			};

			if (!kingside && !queenside)
				return;
			if (king != Position(homeRow, 4) || (kingside && !hasRook(7)) || (queenside && !hasRook(0)))
				throw std::invalid_argument("Castling rights require the king and rook on their starting squares.");
		}

		void validateMaterial(const Board &board, Color color)
		{
			int totalPieces = 0;
			int pawns = 0;
			int queens = 0;
			int rooks = 0;
			int knights = 0;
			int bishopsBySquareColor[2]{};
			for (int row = 0; row < 8; ++row)
			{
				for (int col = 0; col < 8; ++col)
				{
					const Piece *piece = board[row][col].getPiece();
					if (!piece || piece->getColor() != color)
						continue;

					++totalPieces;
					switch (piece->getType())
					{
					case PieceType::PAWN:
						if (row == 0 || row == 7)
							throw std::invalid_argument("Pawns cannot occupy the first or last rank.");
						++pawns;
						break;
					case PieceType::QUEEN:
						++queens;
						break;
					case PieceType::ROOK:
						++rooks;
						break;
					case PieceType::KNIGHT:
						++knights;
						break;
					case PieceType::BISHOP:
						++bishopsBySquareColor[(row + col) % 2];
						break;
					default:
						break;
					}
				}
			}

			if (totalPieces > 16 || pawns > 8)
				throw std::invalid_argument("Each side may have at most 16 pieces and eight pawns.");

			const int extraBishops = std::max(0, bishopsBySquareColor[0] - 1)
				+ std::max(0, bishopsBySquareColor[1] - 1);
			const int requiredPromotions = extraBishops + std::max(0, queens - 1)
				+ std::max(0, rooks - 2) + std::max(0, knights - 2);
			if (requiredPromotions > 8 - pawns)
				throw std::invalid_argument("Too many promoted pieces for the number of remaining pawns.");
		}

		void validateEnPassant(const Board &board, const GameState &state)
		{
			if (!state.enPassantTarget)
				return;
			const Position target = state.enPassantTarget.value();
			const int expectedRow = state.turn == Color::White ? 2 : 5;
			if (target.getX() != expectedRow)
				throw std::invalid_argument("En passant rank does not match the side to move.");

			const Move previous = Move::precedingPawnMove(target, state.turn);
			const int file = target.getY();
			const Piece *pawn = board[previous.getTo().getX()][file].getPiece();
			const bool opponentPawn = pawn && pawn->getType() == PieceType::PAWN && pawn->getColor() != state.turn;
			const bool originEmpty = board[previous.getFrom().getX()][file].isEmpty();
			const bool targetEmpty = board[target.getX()][file].isEmpty();
			if (!opponentPawn || !originEmpty || !targetEmpty || state.halfMoveClock != 0)
				throw std::invalid_argument("En passant requires a preceding double pawn move and a zero halfmove clock.");
		}
	}

	void validateStartingFen(const std::string &fen)
	{
		Board board;
		GameState state;
		FENToBoard(fen, board, state);

		for (Color color : {Color::White, Color::Black})
		{
			validateCastlingRights(board, color, state.castling);
			validateMaterial(board, color);
		}
		if (ChessAttackUtils::isInCheck(board, oppositeColor(state.turn)))
			throw std::invalid_argument("The side that just moved cannot be in check.");
		validateEnPassant(board, state);
	}

	std::string format(const Layout &layout, const GameState &state)
	{
		std::string fen;
		for (size_t i = 0; i < 8; ++i)
		{
			int emptyCount = 0;
			for (size_t j = 0; j < 8; ++j)
			{
				char piece = layout[i][j];
				if (!piece)
					++emptyCount;
				else
				{
					if (emptyCount > 0)
					{
						fen += std::to_string(emptyCount);
						emptyCount = 0;
					}
					fen += piece;
				}
			}
			if (emptyCount > 0)
				fen += std::to_string(emptyCount);
			if (i != 7)
				fen += '/';
		}
		fen += state.turn == Color::White ? " w " : " b ";
		fen += getCastlingRights(state);
		fen += ' ';
		if (state.enPassantTarget.has_value())
		{
			const Position target = state.enPassantTarget.value();
			fen += static_cast<char>('a' + target.getY());
			fen += std::to_string(8 - target.getX());
		}
		else
			fen += '-';
		fen += ' ';
		fen += std::to_string(state.halfMoveClock);
		fen += ' ';
		fen += std::to_string(state.fullMoveNumber);
		return fen;
	}

}
