#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include <Types.hpp>
#include <cstdint>
#include <stdexcept>
#include <string>
#include "PieceSprites.hpp"

namespace chessSDL3
{
	using namespace types;

	class Board
	{
	public:
		// Board Initial state in FEN
		static constexpr const char *FEN_START_BOARD{ "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" };

		static constexpr uint8_t WHITE_KINGSIDE_PERMISSION{ 0b1000 };
		static constexpr uint8_t WHITE_QUEENSIDE_PERMISSION{ 0b0100 };
		static constexpr uint8_t BLACK_KINGSIDE_PERMISSION{ 0b0010 };
		static constexpr uint8_t BLACK_QUEENSIDE_PERMISSION{ 0b001 };

		Board();
		Board( const std::string &fen );

		void Update( SDL_Event &event );
		void Render( SDL_Renderer *renderer );

		std::string ToString() const;
		std::string ToFenString() const;

		void PlacePiece( Color::Color color, Piece::Piece pieceType, Square square );

		static constexpr Square RFtoSquare( int rank, int file )
		{
			if ( rank < 1 || rank > 8 ) return Square::None;
			if ( file < 1 || file > 8 ) return Square::None;

			unsigned int bitPosition = ( ( rank - 1 ) * 8 ) + ( file - 1 );

			// Now, create the bitboard representation for this position
			// by shifting 1ULL (unsigned long long with the 0th bit set)
			// by 'bitPosition' places to the left.
			return static_cast< Square >( 1ULL << bitPosition );
		}

		// Getters
		bool IsDirty() const
		{
			return Dirty_;
		}
		size_t GetHalfMoveClock() const
		{
			return HalfMoveClock_;
		}
		size_t GetFullMoveClock() const
		{
			return FullMoveClock_;
		}
		Color::Color GetCurrentSide() const
		{
			return CurrentSide_;
		}

		const bitboard &GetOccupied( Color::Color color ) const
		{
			if ( color >= Color::Count )
			{
				throw std::out_of_range( "Invalid color for GetOccupied." );
			}
			return Occupied_[ color ];
		}

		// Helper to get all occupied squares (white | black)
		bitboard GetAllOccupied() const
		{
			return Occupied_[ Color::White ] | Occupied_[ Color::Black ];
		}

		const bitboard &GetPieces( Color::Color color, Piece::Piece pieceType ) const
		{
			if ( color >= Color::Count || pieceType >= Piece::Count )
			{
				throw std::out_of_range( "Invalid color or piece type for GetPieces." );
			}
			return Pieces_[ color ][ pieceType ];
		}

		uint8_t GetCastlingRights() const
		{
			return CastlingRights_;
		}
		Square GetEnPassantSquare() const
		{
			return EnPassantSquare_;
		}

	private:
		static void SetBit( bitboard &board, Square square, bool on );
		static bool GetBit( bitboard board, Square square );

		char GetFenChar( Color::Color color, Piece::Piece pieceType ) const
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

		/* State */
		PieceSprites whiteSprites;

		bool Dirty_;

		size_t HalfMoveClock_;
		size_t FullMoveClock_;

		Color::Color CurrentSide_;

		/* Pieces Bitboard */

		// Color literate bitmap of occupied squares
		// occupied[Color::WHITE] and occupied[Color::BLACK] 
		// for occupiedAll -> occupied[Color::WHITE] | occupied[Color::BLACK]
		bitboard Occupied_[ Color::Count ];

		// Color literate bitmap of each PieceType and Color
		bitboard Pieces_[ Color::Count ][ Piece::Count ];

		/* Castling Permissons + En Passante */

		/*
		Rights to castling
		0b0001 for K, 0b0010 for Q, 0b0100 for k, 0b1000 for q
		KQkq -> 0b1111
		*/
		uint8_t CastlingRights_;

		// Current available square for en passante
		// -1 for none || 0->63/Square.A1-H8
		Square EnPassantSquare_;
	};
}
