#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3Error.hpp>
#include <algorithm>
#include <cctype>
#include <cstdint>
#include <stdexcept>
#include <string>
#include "Board.hpp"
#include "FenError.hpp"
#include "Types.hpp"

namespace chessSDL3
{
	using namespace types;

	// Board Class

	// Helper function definitions

	// Converts a rank and file to a square bitmask
	constexpr Square::Square Board::RFtoSquare( int rank, int file )
	{
		if ( rank < 1 || rank > 8 ) return Square::None;
		if ( file < 1 || file > 8 ) return Square::None;

		unsigned int bitPosition = ( ( rank - 1 ) * 8 ) + ( file - 1 );

		// Now, create the bitboard representation for this position
		// by shifting 1ULL (unsigned long long with the 0th bit set)
		// by 'bitPosition' places to the left.
		return static_cast< Square::Square >( 1ULL << bitPosition );
	}

	// Sets or unsets a bit on a bitboard
	void Board::SetBit( bitboard &board, Square::Square square, bool on )
	{
		if ( on )
		{
			board |= square;
		}
		else
		{
			board &= ~square;
		}
	}

	// Gets the state of a bit on a bitboard
	bool Board::GetBit( bitboard board, Square::Square square )
	{
		return ( board & static_cast< bitboard >( square ) ) != 0;
	}

	// Gets the FEN character for a piece
	char Board::GetFenChar( Color::Color color, Piece::Piece pieceType )
	{
		if ( color == Color::White )
		{
			switch ( pieceType )
			{
				case Piece::Pawn: return 'P';
				case Piece::Knight: return 'N';
				case Piece::Rook: return 'R';
				case Piece::Bishop: return 'B';
				case Piece::Queen: return 'Q';
				case Piece::King: return 'K';
				default: return 0;
			}
		}
		else // color == Color::Black
		{
			switch ( pieceType )
			{
				case Piece::Pawn: return 'p';
				case Piece::Knight: return 'n';
				case Piece::Rook: return 'r';
				case Piece::Bishop: return 'b';
				case Piece::Queen: return 'q';
				case Piece::King: return 'k';
				default: return 0;
			}
		}
	}

	SDL_FRect *Board::GetBoardRenderRect( SDL_Renderer *renderer )
	{
		int w, h;
		if ( !SDL_GetRenderOutputSize( renderer, &w, &h ) )
		{
			throw errors::SDL3Error( "Failed to get render output size.", SDL_GetError() );
		}

		float maxAvailable = std::min( w, h );

		float xMid{ w / 2.0f }, yMid{ h / 2.0f };

		float x0{ xMid - maxAvailable / 2.0f };
		float y0{ yMid - maxAvailable / 2.0f };

		return new SDL_FRect{ x0, y0, maxAvailable, maxAvailable };
	}

	// Constructor definitions

	// Creates a standard starting board
	Board::Board( SDL_Renderer *renderer ) :
		Board( FEN_START_BOARD, renderer )
	{}

	// Creates a board from a FEN string
	Board::Board( const std::string &fen, SDL_Renderer *renderer ) :
		Dirty_( true ),
		Renderer_( renderer ),
		CastlingRights_( 0b0000 ),
		BoardSprite_( renderer )
	{
		// Initialize all bitboards to be completely empty
		for ( int color = 0; color < Color::Count; ++color )
		{
			Occupied_[ color ] = 0ULL;
			for ( int pieceType = 0; pieceType < Piece::Count; ++pieceType )
			{
				Pieces_[ color ][ pieceType ] = 0ULL;
			}
		}

		std::string::const_iterator it = fen.begin();
		int rank = 8, file = 1;
		int rankSlashCount = 0;

		// --- 1. Parse Piece Placement ---
		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;

			if ( c == '/' )
			{
				rankSlashCount++;
				if ( file != 9 )
				{ // 9 because file is incremented after placing a piece or skipping empty squares
					throw errors::FenError( fen, "Rank " + std::to_string( rank ) + " has too few or too many squares. Expected 8, found " + std::to_string( file - 1 ) );
				}
				rank--;
				file = 1; // Reset file for the new rank
			}
			else if ( isdigit( c ) )
			{
				int emptySquares = c - '0';
				if ( file + emptySquares > 9 )
				{ // Check if skipping squares goes beyond the rank
					throw errors::FenError( fen, "Too many empty squares specified in rank " + std::to_string( rank ) + " for file " + std::to_string( file ) );
				}
				file += emptySquares;
			}
			else
			{
				 // Handle piece characters
				Color::Color newPieceColor;
				Piece::Piece newPieceType;

				switch ( c )
				{
					case 'p': newPieceColor = Color::Black; newPieceType = Piece::Pawn; break;
					case 'r': newPieceColor = Color::Black; newPieceType = Piece::Rook; break;
					case 'n': newPieceColor = Color::Black; newPieceType = Piece::Knight; break;
					case 'b': newPieceColor = Color::Black; newPieceType = Piece::Bishop; break;
					case 'q': newPieceColor = Color::Black; newPieceType = Piece::Queen; break;
					case 'k': newPieceColor = Color::Black; newPieceType = Piece::King; break;
					case 'P': newPieceColor = Color::White; newPieceType = Piece::Pawn; break;
					case 'R': newPieceColor = Color::White; newPieceType = Piece::Rook; break;
					case 'N': newPieceColor = Color::White; newPieceType = Piece::Knight; break;
					case 'B': newPieceColor = Color::White; newPieceType = Piece::Bishop; break;
					case 'Q': newPieceColor = Color::White; newPieceType = Piece::Queen; break;
					case 'K': newPieceColor = Color::White; newPieceType = Piece::King; break;
					default:
						throw errors::FenError( fen, "Invalid character '" + std::string( 1, c ) + "' in piece placement section." );
				}

				if ( Square::Square newPieceSquare = RFtoSquare( rank, file ); newPieceSquare != Square::None )
				{
					PlacePiece( newPieceColor, newPieceType, newPieceSquare );
				}
				else
				{
						 // This case should ideally be caught by the file != 9 check above,
						 // but as a safeguard, if RFtoSquare returns None, it indicates an issue.
					throw errors::FenError( fen, "Invalid rank/file combination for placing piece: rank " + std::to_string( rank ) + ", file " + std::to_string( file ) );
				}
				file++; // Move to the next file after placing a piece
			}
			++it;
		}

		// Validate rank count
		if ( rankSlashCount != 7 )
		{
			throw errors::FenError( fen, "Invalid number of rank separators. Expected 7, found " + std::to_string( rankSlashCount ) );
		}
		// After parsing all ranks, the last rank must also have 8 squares
		if ( file != 9 && rank == 1 )
		{ // Only check for rank 1, as previous ranks were checked at '/'
			throw errors::FenError( fen, "Last rank has too few or too many squares. Expected 8, found " + std::to_string( file - 1 ) );
		}

		// Ensure there's a space after the piece placement
		if ( it == fen.end() || *it != ' ' )
		{
			throw errors::FenError( fen, "Missing space after piece placement section." );
		}
		++it; // Skip the space

		// --- 2. Parse Active Color ---
		if ( it == fen.end() )
		{
			throw errors::FenError( fen, "FEN string too short. Expected active color." );
		}
		char activeColorChar = *it;
		switch ( activeColorChar )
		{
			case 'w': CurrentSide_ = Color::White; break;
			case 'b': CurrentSide_ = Color::Black; break;
			default:
				throw errors::FenError( fen, "Invalid character for active color: '" + std::string( 1, activeColorChar ) + "'. Expected 'w' (White) or 'b' (Black)." );
		}
		++it; // Move past the active color character

		// Ensure there's a space after the active color selection
		if ( it == fen.end() || *it != ' ' )
		{
			throw errors::FenError( fen, "Missing space after active color section." );
		}
		++it; // Skip the space

		// --- 3. Castling Availability ---
		if ( it == fen.end() )
		{
			throw errors::FenError( fen, "FEN string too short. Expected castling permissions." );
		}

		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;

			// If no castling rights
			if ( c == '-' )
			{
				++it;
				break;
			}

			switch ( c )
			{
				case 'K': CastlingRights_ |= WHITE_KINGSIDE_PERMISSION; break;
				case 'Q': CastlingRights_ |= WHITE_QUEENSIDE_PERMISSION; break;
				case 'k': CastlingRights_ |= BLACK_KINGSIDE_PERMISSION; break;
				case 'q': CastlingRights_ |= BLACK_QUEENSIDE_PERMISSION; break;
				default:
					throw errors::FenError( fen, "Invalid character '" + std::string( 1, c ) + "' in castling permissions section." );
			}

			++it;
		}

		// Ensure there's a space after the castling permissions
		if ( it == fen.end() || *it != ' ' )
		{
			throw errors::FenError( fen, "Missing space after castling permissions section." );
		}
		++it; // Skip the space

		// --- 4. En Passant Square ---
		if ( it == fen.end() )
		{
			throw errors::FenError( fen, "FEN string too short. Expected en passant square." );
		}

		if ( *it == '-' )
		{
			EnPassantSquare_ = Square::None;
			++it;
		}
		else
		{
			int file, rank;
			switch ( *it )
			{
				case 'a':
				case 'b':
				case 'c':
				case 'd':
				case 'e':
				case 'f':
				case 'g':
				case 'h':
					file = ( *it - 'a' ) + 1; // Convert char file to int file (eg. ('e' - 'a') + 1 == (101 - 97) + 1 == 5th file)
					break;
				default:
					throw errors::FenError( fen, "Unexpected En Passant square file: '" + std::string( 1, *it ) + "'. Expected file 'a'-'h'." );
			}
			++it;
			switch ( *it )
			{
				case '1':
				case '2':
				case '3':
				case '4':
				case '5':
				case '6':
				case '7':
				case '8':
					rank = *it - '0'; // Convert char file to int file (eg. '7' - '0' == 55 - 48 == 7th rank)
					break;
				default:
					throw errors::FenError( fen, "Unexpected En Passant square rank: '" + std::string( 1, *it ) + "'. Expected rank '1'-'8'." );
			}
			++it;

			EnPassantSquare_ = RFtoSquare( rank, file );
			if ( EnPassantSquare_ == Square::None )
			{
				throw errors::FenError( fen, "Unexpected En Passant square at rank/file. Rank: '" + std::to_string( rank ) + "', File: '" + std::string( 1, ( file + 'a' ) - 1 ) + "'." );
			}
		}

		// Ensure there's a space after the En Passant square
		if ( it == fen.end() || *it != ' ' )
		{
			throw errors::FenError( fen, "Missing space after En Passant square section." );
		}
		++it; // Skip the space

		// --- 5. Half Move Clocks ---
		if ( it == fen.end() )
		{
			throw errors::FenError( fen, "FEN string too short. Expected half move clock." );
		}

		HalfMoveClock_ = 0;
		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;

			if ( !isdigit( c ) )
			{
				throw errors::FenError( fen, "Unexpected non-digit character: '" + std::string( 1, c ) + "' in half move clock" );
			}

			HalfMoveClock_ *= 10; // Move the digits over one place to make space for new digit
			HalfMoveClock_ += static_cast< size_t >( c ) - '0'; // convert char to actual int value form

			++it;
		}

		// Ensure there's a space after the half move clock
		if ( it == fen.end() || *it != ' ' )
		{
			throw errors::FenError( fen, "Missing space after half move clock section." );
		}
		++it; // Skip the space

		// --- 6. Full Move Clocks ---
		if ( it == fen.end() )
		{
			throw errors::FenError( fen, "FEN string too short. Expected full move clock." );
		}

		FullMoveClock_ = 0;
		while ( it != fen.end() && *it != ' ' )
		{
			char c = *it;

			if ( !isdigit( c ) )
			{
				throw errors::FenError( fen, "Unexpected non-digit character: '" + std::string( 1, c ) + "' in full move clock" );
			}

			FullMoveClock_ *= 10; // Move the digits over one place to make space for new digit
			FullMoveClock_ += static_cast< size_t >( c ) - '0'; // convert char to actual int value form

			++it;
		}

		// Ensure the fen string has no left over information
		if ( it != fen.end() )
		{
			throw errors::FenError( fen, "Extra characters found at the end of the FEN string." );
		}

		BoardSprite_.LoadImage( "Assets/Images/ChessboardSprite.png" );
	}

	void Board::Update( SDL_Event &event )
	{

	}

	void Board::Render()
	{
		if ( !Dirty_ ) return;
		SDL_RenderClear( Renderer_ );

		BoardSprite_.Render( GetBoardRenderRect( Renderer_ ) );

		SDL_RenderPresent( Renderer_ );
		Dirty_ = false;
	}

	std::string Board::ToString() const
	{
		char boardStr[ 73 ] = { 0 };

		const char pieceChars[ Color::Count ][ Piece::Count ] = {
		// White pieces
		{ 'R', 'B', 'K', 'Q', 'N', 'P' },
		// Black pieces
		{ 'r', 'b', 'k', 'q', 'n', 'p' }
		};

		int i = 0;
		// Iterate through ranks from 8 down to 1
		for ( int rank = 7; rank >= 0; --rank )
		{ // Rank 7 is 8th rank (A8-H8), Rank 0 is 1st rank (A1-H1)
			for ( int file = 0; file < 8; ++file )
			{ // File 0 is A, File 7 is H
				char pieceChar = '.'; // Default to empty square

				// Calculate the current square's bitboard value
				bitboard currentSquareBit = 1ULL << ( rank * 8 + file );

				// Check for black pieces first (they take precedence for printing, though either order works)
				for ( int p = 0; p < Piece::Count; ++p )
				{
					if ( Pieces_[ Color::Black ][ p ] & currentSquareBit )
					{
						pieceChar = pieceChars[ Color::Black ][ p ];
						break; // Found a black piece, move to the next square
					}
				}

				// If no black piece was found, check for white pieces
				if ( pieceChar == '.' )
				{ // Only check white if no black piece was found on this square
					for ( int p = 0; p < Piece::Count; ++p )
					{
						if ( Pieces_[ Color::White ][ p ] & currentSquareBit )
						{
							pieceChar = pieceChars[ Color::White ][ p ];
							break; // Found a white piece, move to the next square
						}
					}
				}
				boardStr[ i++ ] = pieceChar;
			}
			boardStr[ i++ ] = '\n';
		}

		return boardStr;
	}

	std::string Board::ToFenString() const
	{
		std::string fen;
		std::string piecePlacement;
		int emptySquares = 0;

		// Part 1: Piece Placement
		for ( int rank = 7; rank >= 0; --rank )
		{
			for ( int file = 0; file < 8; ++file )
			{
				// Use bit position directly for iteration
				Square::Square currentSquare = static_cast< Square::Square >( 1ULL << ( ( rank * 8 ) + file ) );
				char pieceChar = 0;

				for ( int color = 0; color < Color::Count; ++color )
				{
					for ( int pieceType = 0; pieceType < Piece::Count; ++pieceType )
					{
						if ( GetBit( Pieces_[ color ][ pieceType ], currentSquare ) )
						{
							pieceChar = GetFenChar( static_cast< Color::Color >( color ), static_cast< Piece::Piece >( pieceType ) );
							break;
						}
					}
					if ( pieceChar != 0 )
					{
						break;
					}
				}

				if ( pieceChar != 0 )
				{
					if ( emptySquares > 0 )
					{
						piecePlacement += std::to_string( emptySquares );
						emptySquares = 0;
					}
					piecePlacement += pieceChar;
				}
				else
				{
					emptySquares++;
				}
			}

			if ( emptySquares > 0 )
			{
				piecePlacement += std::to_string( emptySquares );
				emptySquares = 0;
			}

			if ( rank > 0 )
			{
				piecePlacement += "/";
			}
		}
		fen += piecePlacement;
		fen += " ";

		// Part 2: Active Color
		fen += ( CurrentSide_ == Color::White ) ? "w" : "b";
		fen += " ";

		// Part 3: Castling Availability
		std::string castlingRights;
		if ( CastlingRights_ & WHITE_KINGSIDE_PERMISSION ) castlingRights += "K";
		if ( CastlingRights_ & WHITE_QUEENSIDE_PERMISSION ) castlingRights += "Q";
		if ( CastlingRights_ & BLACK_KINGSIDE_PERMISSION ) castlingRights += "k";
		if ( CastlingRights_ & BLACK_QUEENSIDE_PERMISSION ) castlingRights += "q";
		if ( castlingRights.empty() ) castlingRights = "-";
		fen += castlingRights;
		fen += " ";

		// Part 4: En Passant Square
		if ( EnPassantSquare_ == Square::None )
		{
			fen += "-";
		}
		else
		{
			// To find the file and rank from a bitmask, we need to find the bit's position
			// The most robust way is to use a loop or bit manipulation tricks.
			// A simple loop is the easiest to read and implement.
			int bitPosition = -1;
			for ( int i = 0; i < 64; ++i )
			{
				if ( EnPassantSquare_ & ( 1ULL << i ) )
				{
					bitPosition = i;
					break;
				}
			}

			if ( bitPosition != -1 )
			{
				int file = bitPosition % 8;
				int rank = bitPosition / 8;
				fen += static_cast< char >( 'a' + file );
				fen += static_cast< char >( '1' + rank );
			}
			else
			{
		  // Should not happen if EnPassantSquare_ is a valid bitmask
				fen += "-";
			}
		}
		fen += " ";

		// Part 5: Half-move Clock
		fen += std::to_string( HalfMoveClock_ );
		fen += " ";

		// Part 6: Full-move Clock
		fen += std::to_string( FullMoveClock_ );

		return fen;
	}

	void Board::PlacePiece( Color::Color color, Piece::Piece pieceType, Square::Square square )
	{
		SetBit( Pieces_[ color ][ pieceType ], square, true );
		SetBit( Occupied_[ color ], square, true );
	}

	// Getter definitions

	bool Board::IsDirty() const
	{
		return Dirty_;
	}
	size_t Board::GetHalfMoveClock() const
	{
		return HalfMoveClock_;
	}
	size_t Board::GetFullMoveClock() const
	{
		return FullMoveClock_;
	}
	Color::Color Board::GetCurrentSide() const
	{
		return CurrentSide_;
	}

	const bitboard &Board::GetOccupied( Color::Color color ) const
	{
		if ( color >= Color::Count )
		{
			throw std::out_of_range( "Invalid color for GetOccupied." );
		}
		return Occupied_[ color ];
	}

	bitboard Board::GetAllOccupied() const
	{
		return Occupied_[ Color::White ] | Occupied_[ Color::Black ];
	}

	const bitboard &Board::GetPieces( Color::Color color, Piece::Piece pieceType ) const
	{
		if ( color >= Color::Count || pieceType >= Piece::Count )
		{
			throw std::out_of_range( "Invalid color or piece type for GetPieces." );
		}
		return Pieces_[ color ][ pieceType ];
	}

	uint8_t Board::GetCastlingRights() const
	{
		return CastlingRights_;
	}

	Square::Square Board::GetEnPassantSquare() const
	{
		return EnPassantSquare_;
	}

	void Board::SetRenderer( SDL_Renderer *renderer )
	{
		this->Renderer_ = renderer;
		BoardSprite_.SetRenderer( renderer );
	}

	void Board::SetDirty( bool dirty )
	{
		this->Dirty_ = dirty;
	}
}