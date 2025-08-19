#pragma once

#include <stdexcept>
#include <string>

namespace chessSDL3
{
	namespace errors
	{
		class STBIError : public std::runtime_error
		{
		public:
			explicit STBIError( const std::string &descriptiveMessage, const std::string &sdlErrorString );
			explicit STBIError( const std::string &descriptiveMessage );

			const std::string &getDescriptiveMessage() const noexcept;
			const std::string &getSdlErrorString() const noexcept;

			const char *what() const noexcept override;

		private:
			std::string descriptiveMessage_;
			std::string stbiErrorString_;
		};
	}
}