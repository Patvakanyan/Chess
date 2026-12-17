#include "include/GameSession.hpp"
#include "network/ChessMove.hpp"

#include <algorithm>
#include <cerrno>
#include <iostream>
#include <system_error>
#include <sys/select.h>
#include <stdexcept>

GameSession::GameSession(ClientConnection &white, ClientConnection &black)
	: whiteClient_(white), blackClient_(black)
{
}

void GameSession::run()
{
	game_.startGame(false);
	std::cout << game_.getFEN() << '\n';

	const auto broadcast = [this](const Message &message)
	{
		whiteClient_.sendLine(message);
		blackClient_.sendLine(message);
	};
	broadcast({MessageType::State, game_.getFEN()});

	const int whiteFd = whiteClient_.socketFd();
	const int blackFd = blackClient_.socketFd();
	if (whiteFd < 0 || blackFd < 0 || whiteFd >= FD_SETSIZE || blackFd >= FD_SETSIZE)
		throw std::runtime_error("Client socket cannot be monitored with select");

	while (!game_.isGameOver())
	{
		fd_set readable;
		FD_ZERO(&readable);
		FD_SET(whiteFd, &readable);
		FD_SET(blackFd, &readable);
		if (::select(std::max(whiteFd, blackFd) + 1, &readable, nullptr, nullptr, nullptr) < 0)
		{
			if (errno == EINTR)
				continue;
			throw std::system_error(errno, std::generic_category(), "Failed to monitor clients");
		}

		for (int player = 0; player < 2 && !game_.isGameOver(); ++player)
		{
			const bool isWhite = player == 0;
			if (!FD_ISSET(isWhite ? whiteFd : blackFd, &readable))
				continue;
			ClientConnection &current = isWhite ? whiteClient_ : blackClient_;
			ClientConnection &opponent = isWhite ? blackClient_ : whiteClient_;
			const std::string playerName = isWhite ? "White" : "Black";
			Message message{};
			try
			{
				const auto received = current.tryReceiveLine();
				if (!received)
					continue;
				message = *received;
			}
			catch (const std::invalid_argument &)
			{
				current.sendLine({MessageType::Error, "Invalid message: line breaks are not allowed"});
				continue;
			}
			catch (const std::runtime_error &error)
			{
				std::cerr << playerName << ": " << error.what() << '\n';
				opponent.sendLine({MessageType::GameOver, playerName + " disconnected"});
				return;
			}

			if (message.type == MessageType::GameOver && message.data == "resign")
			{
				broadcast({MessageType::GameOver, playerName + " resigned"});
				return;
			}
			if (message.type != MessageType::Move)
			{
				current.sendLine({MessageType::Error, "Expected MOVE or GAME_OVER:resign"});
				continue;
			}

			if (isWhite != (game_.getCurrentTurn() == Color::White))
			{
				current.sendLine({MessageType::Error, "It is not your turn"});
				continue;
			}

			try
			{
				Protocol::applyMove(game_, message.data);
			}
			catch (const std::invalid_argument &error)
			{
				current.sendLine({MessageType::Error, error.what()});
				continue;
			}
			catch (const ChessException &error)
			{
				current.sendLine({MessageType::Error, error.what()});
				continue;
			}

			// Confirm every accepted move to both clients, including its sender.
			broadcast(message);
			if (game_.isGameOver())
			{
				std::string result;
				switch (game_.getResult())
				{
				case ChessGameResult::Checkmate: result = "Checkmate: " + playerName + " wins"; break;
				case ChessGameResult::Stalemate: result = "Stalemate: draw"; break;
				default: result = "Draw"; break;
				}
				broadcast({MessageType::GameOver, result});
			}
		}
	}
}
