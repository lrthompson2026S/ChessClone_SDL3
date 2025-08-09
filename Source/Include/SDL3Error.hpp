#ifndef CHESSSDL3_SDL3Error_H
#define CHESSSDL3_SDL3Error_H

#include <stdexcept>
#include <string>

namespace chessSDL3
{
	namespace errors
	{
		class SDL3Error : public std::runtime_error
		{
		public:
			// Constructor that takes a descriptive message and the SDL error string.
			// It's recommended to call SDL_GetError() *before* constructing this,
			// as subsequent SDL calls might clear the error.
			explicit SDL3Error( const std::string &descriptiveMessage, const std::string &sdlErrorString )
				: std::runtime_error( "SDL Error: " + descriptiveMessage + " | " + sdlErrorString ),
				descriptiveMessage_( descriptiveMessage ),
				sdlErrorString_( sdlErrorString )
			{}

			// Constructor that takes only a descriptive message.
			// This can be used if SDL_GetError() isn't relevant or has already been consumed.
			explicit SDL3Error( const std::string &descriptiveMessage )
				: std::runtime_error( "SDL Error: " + descriptiveMessage ),
				descriptiveMessage_( descriptiveMessage ),
				sdlErrorString_( "" ) // Initialize as empty
			{}

			// Public getter for the custom descriptive message
			const std::string &getDescriptiveMessage() const noexcept
			{
				return descriptiveMessage_;
			}

			// Public getter for the SDL-specific error string (from SDL_GetError())
			const std::string &getSdlErrorString() const noexcept
			{
				return sdlErrorString_;
			}

			// Override what() to provide a comprehensive message including both parts
			const char *what() const noexcept override
			{
				// The message is already constructed in the base std::runtime_error
				// so we just return its what().
				return std::runtime_error::what();
			}

		private:
			std::string descriptiveMessage_; // Your custom message (e.g., "Creating window failed")
			std::string sdlErrorString_;     // The error string from SDL_GetError()
		};
	}
}

#endif // !CHESSSDL3_SDL3Error_H