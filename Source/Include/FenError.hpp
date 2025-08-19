#pragma once

#include <stdexcept>
#include <string>

namespace chessSDL3
{
	namespace errors
	{
		class FenError : std::runtime_error
		{
		public:
			explicit FenError( const std::string &fen_string, const std::string &message );
			explicit FenError( const std::string &message );

			const std::string &getFenString() const noexcept;
			const std::string &getErrorMessage() const noexcept;

			const char *what() const noexcept override;

		private:
			std::string fenString_;
			std::string errorMessage_;
		};
	}
}