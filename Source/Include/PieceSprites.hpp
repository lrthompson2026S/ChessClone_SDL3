#pragma once

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <array>
#include <stdexcept>
#include <string>
#include "SDL3Error.hpp"
#include "Types.hpp"

/**
 * PieceSprites
 * A grid-based spritesheet helper with arbitrary tile sizes and offsets.
 *
 * Layout model (all units in pixels of the *decoded* texture):
 *  - originX, originY: top-left of tile (0,0) inside the image
 *  - strideX, strideY: distance between the start of adjacent tiles
 *  - tileW, tileH: width/height of each tile
 *  - index map: which (col,row) each Piece::Piece uses
 *      default col order: R(0),B(1),K(2),Q(3),P(4),N(5), all row=0
 */

namespace chessSDL3
{
	using namespace types;

	class PieceSprites
	{
	public:
		struct Index
		{
			int col, row;
		};
		struct Options
		{
			int tileW = 400;
			int tileH = 400;
			int columns = 6;       // how many columns the *sheet* has (for bounds checking)
			int rows = 1;       // how many rows the *sheet* has
			int originX = 0;       // pixel x where tile(0,0) begins
			int originY = 0;       // pixel y where tile(0,0) begins
			int strideX = 400;     // pixel delta from tile(c,r) to tile(c+1,r)
			int strideY = 400;     // pixel delta from tile(c,r) to tile(c,r+1)
			std::array<Index, Piece::Count> indexByPiece = { {
				{0,0}, // Rook
				{1,0}, // Bishop
				{2,0}, // King
				{3,0}, // Queen
				{4,0}, // Pawn
				{5,0}  // Knight
			} };
		};

		PieceSprites( SDL_Renderer *r, const std::string &path, const Options &opt )
			: m_r( r ), m_opt( opt )
		{
			if ( !m_r ) throw std::runtime_error( "PieceSprites: renderer is null." );

			// Try SVG first (if supported), else generic load.
			SDL_RWops *rw = SDL_RWFromFile( path.c_str(), "rb" );
			if ( !rw ) throw errors::SDL3Error( std::string( "Open failed: " ), SDL_GetError() );

			SDL_Surface *s = nullptr;

			// Try SVG decode path (if available in your SDL_image build)
			// Signature in SDL3_image: IMG_LoadSVG_RW(rw, width, height)
			// We’ll request a sensible raster size: columns*tileW by rows*tileH
			{
				// If your linkage doesn't include SVG, this call will return nullptr.
				s = IMG_LoadSVG_RW( rw, m_opt.columns * m_opt.tileW, m_opt.rows * m_opt.tileH );
			}
			if ( !s )
			{
				SDL_RWseek( rw, 0, SDL_RW_SEEK_SET );
				s = IMG_Load_RW( rw, 1 ); // closes rw
			}
			else
			{
				SDL_RWclose( rw );
			}
			if ( !s ) throw std::runtime_error( std::string( "IMG load failed: " ) + IMG_GetError() );

			// Convert to a known alpha format
			SDL_PixelFormatDetails want{ SDL_PIXELFORMAT_RGBA32 };
			SDL_Surface *fmt = SDL_ConvertSurface( s, &want );
			SDL_DestroySurface( s );
			if ( !fmt ) throw std::runtime_error( std::string( "ConvertSurface failed: " ) + SDL_GetError() );

			m_tex = SDL_CreateTextureFromSurface( m_r, fmt );
			SDL_DestroySurface( fmt );
			if ( !m_tex ) throw std::runtime_error( std::string( "CreateTexture failed: " ) + SDL_GetError() );

			SDL_QueryTexture( m_tex, nullptr, nullptr, &m_texW, &m_texH );
		}

		~PieceSprites()
		{
			if ( m_tex ) SDL_DestroyTexture( m_tex );
		}

		void setTint( Uint8 r, Uint8 g, Uint8 b )
		{
			SDL_SetTextureColorMod( m_tex, r, g, b );
		}
		void clearTint()
		{
			SDL_SetTextureColorMod( m_tex, 255, 255, 255 );
		}
		void setAlpha( Uint8 a )
		{
			SDL_SetTextureAlphaMod( m_tex, a );
		}

		// Draw by enum
		bool draw( Piece::Piece p, const SDL_FRect &dst ) const
		{
			SDL_FRect src = srcRectFor( p );
			return SDL_RenderTexture( m_r, m_tex, &src, &dst ) == 0;
		}
		bool draw( Piece::Piece p, const SDL_Rect &dst ) const
		{
			SDL_FRect fd{ ( float ) dst.x, ( float ) dst.y, ( float ) dst.w, ( float ) dst.h };
			return draw( p, fd );
		}

		// If you want direct access:
		SDL_FRect srcRectFor( Piece::Piece p ) const
		{
			const auto &idx = m_opt.indexByPiece[ p ];
			const float sx = ( float ) ( m_opt.originX + idx.col * m_opt.strideX );
			const float sy = ( float ) ( m_opt.originY + idx.row * m_opt.strideY );
			return SDL_FRect{ sx, sy, ( float ) m_opt.tileW, ( float ) m_opt.tileH };
		}

	private:
		SDL_Renderer *m_r = nullptr;
		SDL_Texture *m_tex = nullptr;
		int m_texW = 0, m_texH = 0;
		Options m_opt;
	};
}