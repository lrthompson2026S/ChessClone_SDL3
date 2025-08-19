#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include "Sprite.hpp"
#include "Types.hpp"

#include <SDL3/SDL_rect.h>
#include <cstdint>
#include <string>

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
		static constexpr uint8_t BLACK_QUEENSIDE_PERMISSION{ 0b0001 };

		Board( SDL_Renderer *renderer );
		Board( const std::string &fen, SDL_Renderer *renderer );

		void Update( SDL_Event &event );
		void Render();

		std::string ToString() const;
		std::string ToFenString() const;

		void PlacePiece( Color::Color color, Piece::Piece pieceType, Square::Square square );

		static constexpr Square::Square RFtoSquare( int rank, int file );

		// Getters
		bool IsDirty() const;
		size_t GetHalfMoveClock() const;
		size_t GetFullMoveClock() const;
		Color::Color GetCurrentSide() const;

		const bitboard &GetOccupied( Color::Color color ) const;

		// Helper to get all occupied squares (white | black)
		bitboard GetAllOccupied() const;

		const bitboard &GetPieces( Color::Color color, Piece::Piece pieceType ) const;

		uint8_t GetCastlingRights() const;
		Square::Square GetEnPassantSquare() const;

		void SetRenderer( SDL_Renderer *renderer );

		void SetDirty( bool dirty );

	private:
		static void SetBit( bitboard &board, Square::Square square, bool on );
		static bool GetBit( bitboard board, Square::Square square );

		static char GetFenChar( Color::Color color, Piece::Piece pieceType );

		// Calculates the maximum size the board can be rendered at
		static SDL_FRect *GetBoardRenderRect( SDL_Renderer *renderer );

		// Renderering
		SDL_Renderer *Renderer_;
		Sprite BoardSprite_;

		/* State */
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
		Square::Square EnPassantSquare_;
	};
}