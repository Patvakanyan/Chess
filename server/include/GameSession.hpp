#pragma once

#include "ClientConnection.hpp"
#include "chess/Game.hpp"

class GameSession
{
private:
	ClientConnection &whiteClient_;
	ClientConnection &blackClient_;

	Game game_;

public:
	GameSession(ClientConnection &white, ClientConnection &black);

	void run();
};
