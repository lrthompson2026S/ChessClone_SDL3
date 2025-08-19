#include <stdexcept>
#include <string>
#include "STBIError.hpp"

namespace chessSDL3
{
	namespace errors
	{
		STBIError::STBIError( const std::string &descriptiveMessage, const std::string &sdlErrorString ) :
			std::runtime_error( "STBI Error: " + descriptiveMessage + " | " + sdlErrorString ),
			descriptiveMessage_( descriptiveMessage ),
			stbiErrorString_( sdlErrorString )
		{}

		STBIError::STBIError( const std::string &descriptiveMessage ) :
			std::runtime_error( "STBI Error: " + descriptiveMessage ),
			descriptiveMessage_( descriptiveMessage ),
			stbiErrorString_( "" )
		{}

		const std::string &STBIError::getDescriptiveMessage() const noexcept
		{
			return descriptiveMessage_;
		}

		const std::string &STBIError::getSdlErrorString() const noexcept
		{
			return stbiErrorString_;
		}

		const char *STBIError::what() const noexcept
		{
			return std::runtime_error::what();
		}
	}
}