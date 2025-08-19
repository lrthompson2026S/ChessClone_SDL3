#include <stdexcept>
#include <string>
#include "SDL3Error.hpp"

namespace chessSDL3
{
	namespace errors
	{
		SDL3Error::SDL3Error( const std::string &descriptiveMessage, const std::string &sdlErrorString ) :
			std::runtime_error( "SDL Error: " + descriptiveMessage + " | " + sdlErrorString ),
			descriptiveMessage_( descriptiveMessage ),
			sdlErrorString_( sdlErrorString )
		{}

		SDL3Error::SDL3Error( const std::string &descriptiveMessage ) :
			std::runtime_error( "SDL Error: " + descriptiveMessage ),
			descriptiveMessage_( descriptiveMessage ),
			sdlErrorString_( "" )
		{}

		const std::string &SDL3Error::getDescriptiveMessage() const noexcept
		{
			return descriptiveMessage_;
		}

		const std::string &SDL3Error::getSdlErrorString() const noexcept
		{
			return sdlErrorString_;
		}

		const char *SDL3Error::what() const noexcept
		{
			return std::runtime_error::what();
		}
	}
}