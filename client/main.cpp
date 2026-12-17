#include "ClientConnection.hpp"
#include "network/ChessMove.hpp"

#include <algorithm>
#include <cerrno>
#include <charconv>
#include <deque>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>
#include <system_error>
#include <sys/select.h>
#include <unistd.h>
#include <utility>

namespace
{
	uint16_t parsePort(const std::string &text)
	{
		unsigned int port = 0;
		const auto result = std::from_chars(text.data(), text.data() + text.size(), port);
		if (result.ec != std::errc{} || result.ptr != text.data() + text.size() ||
			port == 0 || port > std::numeric_limits<uint16_t>::max())
			throw std::invalid_argument("Port must be a number between 1 and 65535");
		return static_cast<uint16_t>(port);
	}
}

int main(int argc, char **argv)
{
	if (argc > 3 || (argc == 2 && std::string(argv[1]) == "--help"))
	{
		std::cout << "Usage: " << argv[0] << " [server-ip] [port]\n";
		return argc > 3 ? 1 : 0;
	}

	try
	{
		const std::string serverIp = argc > 1 ? argv[1] : "127.0.0.1";
		const uint16_t serverPort = argc > 2 ? parsePort(argv[2]) : 5555;
		ClientConnection connection(serverIp, serverPort);
		connection.connectToServer();
		std::cout << "Connected to " << serverIp << ':' << serverPort << std::endl;
		std::string ourColor;
		Game game;
		bool hasGameState = false;
		bool awaitingMoveResult = false;
		bool ourTurn = false;
		bool inputClosed = false;
		std::string inputBuffer;
		std::deque<std::string> inputLines;
		const int socketFd = connection.socketFd();
		if (socketFd < 0 || socketFd >= FD_SETSIZE)
			throw std::runtime_error("Server socket cannot be monitored with select");
		const auto prompt = []() {
			std::cout << "Your move (e.g. e2e4), or quit: " << std::flush;
		};
		std::cout << "Type quit at any time to resign.\n";

		while (true)
		{
			fd_set readable;
			FD_ZERO(&readable);
			FD_SET(socketFd, &readable);
			if (hasGameState && !inputClosed)
				FD_SET(STDIN_FILENO, &readable);
			timeval immediate{};
			const bool canUseInput = (ourTurn && !inputLines.empty()) ||
				(inputClosed && inputLines.empty());
			const int ready = ::select(std::max(socketFd, STDIN_FILENO) + 1,
				&readable, nullptr, nullptr, canUseInput ? &immediate : nullptr);
			if (ready < 0)
			{
				if (errno == EINTR)
					continue;
				throw std::system_error(errno, std::generic_category(), "Failed to monitor game input");
			}

			// Server messages take priority over queued console input.
			if (!FD_ISSET(socketFd, &readable))
			{
				if (hasGameState && !inputClosed && FD_ISSET(STDIN_FILENO, &readable))
				{
					char character;
					const ssize_t count = ::read(STDIN_FILENO, &character, 1);
					if (count < 0)
					{
						if (errno == EINTR)
							continue;
						throw std::system_error(errno, std::generic_category(), "Failed to read console input");
					}
					if (count == 0)
						inputClosed = true;
					if (count == 0 || character == '\n')
					{
						if (inputBuffer == "quit")
						{
							connection.sendLine({MessageType::GameOver, "resign"});
							std::cout << "You resigned.\n";
							return 0;
						}
						if (!inputBuffer.empty())
							inputLines.push_back(std::exchange(inputBuffer, {}));
					}
					else
						inputBuffer += character;
				}
				if (inputClosed && inputLines.empty())
				{
					connection.sendLine({MessageType::GameOver, "resign"});
					std::cout << "You resigned.\n";
					return 0;
				}
				if (ourTurn && !inputLines.empty())
				{
					const std::string move = inputLines.front();
					inputLines.pop_front();
					try
					{
						connection.sendLine({MessageType::Move, move});
						awaitingMoveResult = true;
						ourTurn = false;
					}
					catch (const std::invalid_argument &error)
					{
						std::cerr << "Invalid move message: " << error.what() << '\n';
						prompt();
					}
					catch (const std::length_error &error)
					{
						std::cerr << "Invalid move message: " << error.what() << '\n';
						prompt();
					}
				}
				continue;
			}
			const auto received = connection.tryReceiveLine();
			if (!received)
				continue;
			const Message message = *received;
			std::cout << "[server] " << Protocol::toString(message.type) << ": " << message.data << std::endl;
			if (message.type == MessageType::GameOver)
				return 0;
			if (message.type == MessageType::UNKNOWN)
				return 1;

			if (message.type == MessageType::Role)
			{
				if (message.data == "COLOR WHITE")
					ourColor = "w";
				else if (message.data == "COLOR BLACK")
					ourColor = "b";
				else
					throw std::runtime_error("Invalid player role");
			}

			ourTurn = false;
			if (message.type == MessageType::State && message.data != "WAITING FOR OPPONENT")
			{
				if (ourColor.empty())
					throw std::runtime_error("Game state received before player role");
				game.FENToBoard(message.data);
				hasGameState = true;
				awaitingMoveResult = false;
				ourTurn = !game.isGameOver() &&
					(game.getCurrentTurn() == Color::White ? "w" : "b") == ourColor;
			}
			else if (message.type == MessageType::Move)
			{
				if (!hasGameState)
					throw std::runtime_error("Move received before initial game state");
				// Apply only the server's confirmation, never the outgoing request.
				Protocol::applyMove(game, message.data);
				awaitingMoveResult = false;
				std::cout << "[local] FEN: " << game.getFEN() << std::endl;
				ourTurn = !game.isGameOver() &&
					(game.getCurrentTurn() == Color::White ? "w" : "b") == ourColor;
			}
			else if (message.type == MessageType::Error && awaitingMoveResult)
			{
				ourTurn = true;
			}
			if (ourTurn)
				prompt();
		}
	}
	catch (const ClientConnection::ConnectionClosed &)
	{
		std::cout << "Server disconnected.\n";
	}
	catch (const ChessException &error)
	{
		std::cerr << "Game synchronization error: " << error.what() << '\n';
		return 1;
	}
	catch (const std::exception &error)
	{
		std::cerr << "Error: " << error.what() << '\n';
		return 1;
	}
	return 0;
}
