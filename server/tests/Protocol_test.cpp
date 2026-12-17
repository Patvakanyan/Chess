#include "network/Protocol.hpp"

#include <iostream>
#include <stdexcept>

int main()
{
	try
	{
		for (const char *frame : {"MOVE:e2e4\r", "MOVE:e2e4\r\n",
			"MOVE:e2\re4", "MOVE:e2e4\nGAME_OVER:resign", "MOVE:e2e4\n\n"})
		{
			bool rejected = false;
			try
			{
				Protocol::parse(frame);
			}
			catch (const std::invalid_argument &)
			{
				rejected = true;
			}
			if (!rejected)
				throw std::runtime_error("Parser accepted a forbidden line break");
		}
		for (const char *frame : {"MOVE:e2e4", "MOVE:e2e4\n"})
		{
			const Message parsed = Protocol::parse(frame);
			if (parsed.type != MessageType::Move || parsed.data != "e2e4" ||
				Protocol::serialize(parsed) != "MOVE:e2e4\n")
				throw std::runtime_error("Valid frame failed to round-trip");
		}
		const Message state = Protocol::parse("STATE:ready:now\n");
		if (state.type != MessageType::State || state.data != "ready:now")
			throw std::runtime_error("Parser changed a colon in the payload");
		std::cout << "PASS: protocol line-break validation and valid frames\n";
		return 0;
	}
	catch (const std::exception &error)
	{
		std::cerr << "FAIL: " << error.what() << '\n';
		return 1;
	}
}
