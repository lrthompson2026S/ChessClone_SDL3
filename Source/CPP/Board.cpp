#include "Board.h"
#include <iostream>

namespace ChessClone_SDL3
{
	Board::Board() : Board( FEN_START_BOARD )
	{}

	Board::Board( const std::string &fen ) : Dirty_( true )
	{
		// rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1
		// Initialize all bitboards to 0
		for ( int c = 0; c < static_cast< int >( Color::LAST ); ++c )
		{
			for ( int p = 0; p < static_cast< int >( PieceType::LAST ); ++p )
			{
				Pieces_[ c ][ p ] = 0;
			}
			Occupied_[ c ] = 0; // Initialize occupied bitboards
		}

		int i = 0;

		// piece positions
		bool spaceEncountered = false;
		int offset = 0;
		while ( i < fen.length() && !spaceEncountered )
		{
			switch ( fen.at( i ) )
			{
				case ' ':
					spaceEncountered = true;
					break;
				case 'r':
					PlacePiece( Color::BLACK, PieceType::ROOK, i++ );
					break;
				case 'n':
					PlacePiece( Color::BLACK, PieceType::KNIGHT, i++ );
					break;
				case 'b':
					PlacePiece( Color::BLACK, PieceType::BISHOP, i++ );
					break;
				case 'q':
					PlacePiece( Color::BLACK, PieceType::QUEEN, i++ );
					break;
				case 'k':
					PlacePiece( Color::BLACK, PieceType::KING, i++ );
					break;
				case 'p':
					PlacePiece( Color::BLACK, PieceType::PAWN, i++ );
					break;
				case 'R':
					PlacePiece( Color::WHITE, PieceType::ROOK, i++ );
					break;
				case 'N':
					PlacePiece( Color::WHITE, PieceType::KNIGHT, i++ );
					break;
				case 'B':
					PlacePiece( Color::WHITE, PieceType::BISHOP, i++ );
					break;
				case 'Q':
					PlacePiece( Color::WHITE, PieceType::QUEEN, i++ );
					break;
				case 'K':
					PlacePiece( Color::WHITE, PieceType::KING, i++ );
					break;
				case 'P':
					PlacePiece( Color::WHITE, PieceType::PAWN, i++ );
					break;
			}
		}
	}

	void Board::Update( const std::vector<SDL_Event> &events )
	{}

	void Board::Render( const SDL_Renderer *renderer )
	{
		if ( !Dirty_ ) return;
		else Dirty_ = false;

		// Calculate all occupied squares by combining white and black occupied bitboards
		Bitboard allOccupiedSquares = ( Occupied_[ static_cast< size_t >( Color::WHITE ) ] | 
										Occupied_[ static_cast< size_t >( Color::BLACK ) ] );

		std::cout << "Board Occupancy (1 = occupied, 0 = empty):" << std::endl;
		for ( int i = 0; i < 64; ++i ) // Iterate through all 64 squares
		{
			// Print '1' if the square is occupied, '0' otherwise
			if ( ( allOccupiedSquares >> i ) & 1 )
			{
				std::cout << "1 ";
			}
			else
			{
				std::cout << "0 ";
			}

			// After every 8 squares, print a newline to form the 8x8 grid
			if ( ( i + 1 ) % 8 == 0 )
			{
				std::cout << std::endl;
			}
		}
		std::cout << std::endl; // Add an extra newline for better spacing
	}

	void Board::PlacePiece( Color color, PieceType pieceType, Square square )
	{
		PlacePiece( color, pieceType, static_cast< int >( square ) );
	}

	void Board::PlacePiece( Color color, PieceType pieceType, int square )
	{
		SetBit( Pieces_[ static_cast< size_t >( color ) ][ static_cast< size_t >( pieceType ) ], square, 1 );
	}

	void Board::SetBit( Bitboard &board, int index, bool val )
	{
		if ( val )
		{
			board |= ( static_cast< Bitboard >( 1 ) << index );
		}
		else
		{
			board &= ( ~( static_cast< Bitboard >( 1 ) << index ) );
		}
	}
}