#ifndef Board_H
#define Board_H

#include <SDL3/SDL.h>
#include <vector>
#include <array>
#include <string>
#include "Types.h"

namespace ChessClone_SDL3
{
	class Board
	{
	public:
		Board();
		Board( const std::string &fen );
		void Update( const std::vector<SDL_Event> &events );
		void Render( const SDL_Renderer *renderer );

		void PlacePiece( Color color, PieceType pieceType, Square square );
		void PlacePiece( Color color, PieceType pieceType, int square );
	private:
		void SetBit( Bitboard &board, int index, bool val );

		/* State */
		bool Dirty_;

		size_t HalfMoveClock_{ 0 };
		size_t FullMoveClock_{ 0 };

		Color CurrentSide_{ Color::WHITE };

		// Board Initial state in FEN
		static constexpr const char *FEN_START_BOARD{ "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" };

		/* Pieces Bitboard */

		// Color literate bitmap of occupied squares
		// occupied[Color::WHITE] and occupied[Color::BLACK] 
		// for occupiedAll -> occupied[Color::WHITE] | occupied[Color::BLACK]
		Bitboard Occupied_[ static_cast< size_t >( Color::LAST ) ];

		// Color literate bitmap of each PieceType and Color
		Bitboard Pieces_[ static_cast< size_t >( Color::LAST ) ][ static_cast< size_t >( PieceType::LAST ) ];

		/* Castling Permissons + En Passante */

		// Rights to castling
		// 0b0001 for WK, 0b0010 for WQ, 0b0100 for BK, 0b1000 for BQ
		uint8_t CastlingRights_;

		// Current available square for en passante
		// -1 for none || 0->63/Square.A1-H8
		Square EnPassantSquare_{ Square::NONE };
	};
}

#endif // !Board_H
