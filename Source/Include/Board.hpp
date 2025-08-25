#pragma once

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_render.h>
#include "Sprite.hpp"
#include "Types.hpp"

#include <SDL3/SDL_rect.h>
#include <Spritesheet.hpp>
#include <cstdint>
#include <string>
#include <vector>

namespace chessSDL3
{
	using namespace types;

	class Board
	{
	public:
		static constexpr const char *FEN_START_BOARD{ "rnbqkbnr/pppppppp/8/2BR1B2/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1" };

		Board( SDL_Renderer *renderer );
		Board( const std::string &fen, SDL_Renderer *renderer );

		void Update( SDL_Event &event );
		void Render();

		std::string ToString() const;
		std::string ToFenString() const;

		void PlacePiece( Color::Color color, Piece::Piece pieceType, Square::Square square );
		void RemovePiece( Square::Square square );
		void MovePiece( Square::Square old_square, Square::Square new_square );

		void LoadAssets();

		static constexpr Square::Square RFtoSquare( int rank, int file );
		static constexpr int SquareToIndex( Square::Square square );
		static constexpr Square::Square IndexToSquare( int index );

		bool IsDirty() const;
		size_t GetHalfMoveClock() const;
		size_t GetFullMoveClock() const;
		Color::Color GetCurrentSide() const;

		const bitboard &GetOccupiedSquares( Color::Color color ) const;
		bitboard GetAllOccupiedSquares() const;

		const bitboard &GetPieceBitboards( Color::Color color, Piece::Piece pieceType ) const;

		uint8_t GetCastlingRights() const;
		Square::Square GetEnPassantSquare() const;

		void SetRenderer( SDL_Renderer *renderer );
		void SetDirty( bool dirty );

		void UpdateRenderSizes();

	private:
		// FEN Parsing Helper Functions
		void ParseFenPiecePlacement( std::string::const_iterator &it, const std::string &fen );
		void ParseFenActiveColor( std::string::const_iterator &it, const std::string &fen );
		void ParseFenCastlingRights( std::string::const_iterator &it, const std::string &fen );
		void ParseFenEnPassant( std::string::const_iterator &it, const std::string &fen );
		void ParseFenHalfMoveClock( std::string::const_iterator &it, const std::string &fen );
		void ParseFenFullMoveClock( std::string::const_iterator &it, const std::string &fen );

		Square::Square MousePosToSquare( float x, float y ) const;

		void GenerateLegalMoves();

		void HandleClick();

		static constexpr uint8_t WHITE_KINGSIDE_PERMISSION{ 0b1000 };
		static constexpr uint8_t WHITE_QUEENSIDE_PERMISSION{ 0b0100 };
		static constexpr uint8_t BLACK_KINGSIDE_PERMISSION{ 0b0010 };
		static constexpr uint8_t BLACK_QUEENSIDE_PERMISSION{ 0b0001 };

		static void SetBit( bitboard &board, Square::Square square, bool on );
		static bool GetBit( bitboard board, Square::Square square );
		static char GetFenChar( Color::Color color, Piece::Piece pieceType );

		void RenderPieces() const;
		void RenderHighlights() const;
		void UpdateBoardRenderRect();

		SDL_Renderer *Renderer_;
		struct
		{
			SDL_FRect rect;
			float scale;
			float borderOffsetX;
			float borderOffsetY;
			float pieceSize;
		} RenderSizes_;

		Sprite BoardSprite_;
		Spritesheet PieceSprites_;
		Spritesheet HighlightSprites_;

		bool Dirty_;
		size_t HalfMoveClock_;
		size_t FullMoveClock_;
		Color::Color CurrentSide_;

		bitboard OccupiedSquares_[ Color::Count ];
		bitboard PieceBitboards_[ Color::Count ][ Piece::Count ];
		Square::Data SquareData_[ 64 ];

		uint8_t CastlingRights_;
		Square::Square EnPassantSquare_;
		Square::Square SelectedSquare_;

		std::vector<Square::Square> LegalMoves_;
	};
}