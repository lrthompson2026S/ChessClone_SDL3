#pragma once

#include <stdexcept>
#include <string>

namespace chessSDL3
{
	namespace errors
	{
		class SDL3Error : public std::runtime_error
		{
		public:
			explicit SDL3Error( const std::string &descriptiveMessage, const std::string &sdlErrorString );
			explicit SDL3Error( const std::string &descriptiveMessage );

			const std::string &getDescriptiveMessage() const noexcept;
			const std::string &getSdlErrorString() const noexcept;

			const char *what() const noexcept override;

		private:
			std::string descriptiveMessage_;
			std::string sdlErrorString_;
		};
	}
}