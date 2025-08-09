#ifndef CHESSSDL3_FenError_H
#define CHESSSDL3_FenError_H

#include <stdexcept>
#include <string>

namespace chessSDL3
{
	namespace errors
	{
		class FenError : std::runtime_error
		{
		public:
			// Constructor that takes the FEN string that caused the error
			// and a descriptive message.
			explicit FenError( const std::string &fen_string, const std::string &message )
				: std::runtime_error( "Invalid FEN: '" + fen_string + "' - " + message ),
				fenString_( fen_string ),
				errorMessage_( message )
			{}

			// You can also add a constructor for just a message,
			// if the FEN string itself isn't always available/relevant.
			explicit FenError( const std::string &message )
				: std::runtime_error( "Invalid FEN: " + message ),
				fenString_( "" ), // Initialize as empty or some indicator
				errorMessage_( message )
			{}

			// Public getter for the problematic FEN string
			const std::string &getFenString() const noexcept
			{
				return fenString_;
			}

			// Public getter for the specific error message
			const std::string &getErrorMessage() const noexcept
			{
				return errorMessage_;
			}

			const char *what() const noexcept override
			{
				// You can construct a more specific message here if the base what() isn't enough.
				// For example, combine internal data members into the message.
				// However, if you pass a good message to the base std::runtime_error constructor,
				// its what() is usually sufficient.
				return std::runtime_error::what();
			}

		private:
			std::string fenString_;    // Store the problematic FEN string
			std::string errorMessage_; // Store the specific reason for the error
		};
	}
}

#endif // !CHESSSDL3_FenError_H