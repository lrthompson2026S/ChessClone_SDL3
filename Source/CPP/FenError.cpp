#include <stdexcept>
#include <string>
#include "FenError.hpp"

namespace chessSDL3
{
	namespace errors
	{
		FenError::FenError( const std::string &fen_string, const std::string &message ) :
			std::runtime_error( "Invalid FEN: '" + fen_string + "' - " + message ),
			fenString_( fen_string ),
			errorMessage_( message )
		{}

		FenError::FenError( const std::string &message ) :
			std::runtime_error( "Invalid FEN: " + message ),
			fenString_( "" ),
			errorMessage_( message )
		{}

		const std::string &FenError::getFenString() const noexcept
		{
			return fenString_;
		}

		const std::string &FenError::getErrorMessage() const noexcept
		{
			return errorMessage_;
		}

		const char *FenError::what() const noexcept
		{
			return std::runtime_error::what();
		}
	}
}