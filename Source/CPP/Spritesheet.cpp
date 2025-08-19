#include <SDL3/SDL_error.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3Error.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
#include "Sprite.hpp"
#include "Spritesheet.hpp"

namespace chessSDL3
{
	Spritesheet::Spritesheet() : Sprite()
	{}

	Spritesheet::Spritesheet( SDL_Renderer *renderer ) : Sprite( renderer )
	{}

	Spritesheet::~Spritesheet()
	{
		Destroy();
	}

	void Spritesheet::LoadSheet( std::string path,
								 float frameWidth, float frameHeight, int numRows, int numCols,
								 SheetData::Padding padding )
	{
		LoadImage( path );
		LoadSheet( std::move( ImageData_ ), frameWidth, frameHeight, numRows, numCols, padding );
	}

	void Spritesheet::LoadSheet( std::string path, std::unique_ptr<SheetData> sheetData )
	{
		LoadImage( path );
		LoadSheet( std::move( ImageData_ ), std::move( sheetData ) );
	}

	void Spritesheet::LoadSheet( void *pixels, int width, int height, int pitch, SDL_PixelFormat format,
								 float frameWidth, float frameHeight, int numRows, int numCols,
								 SheetData::Padding padding )
	{
		LoadImage( pixels, width, height, pitch, format );
		LoadSheet( std::move( ImageData_ ), frameWidth, frameHeight, numRows, numCols, padding );
	}

	void Spritesheet::LoadSheet( void *pixels, int width, int height, int pitch, SDL_PixelFormat format,
								 std::unique_ptr<SheetData> sheetData )
	{
		LoadImage( pixels, width, height, pitch, format );
		LoadSheet( std::move( ImageData_ ), std::move( sheetData ) );
	}

	void Spritesheet::LoadSheet( std::unique_ptr<ImageData> imgData,
								 float frameWidth, float frameHeight, int numRows, int numCols,
								 SheetData::Padding padding )
	{
		Destroy();

		if ( imgData == nullptr )
		{
			throw std::invalid_argument( "Image data cannot be null." );
		}

		Sprite::LoadImage( std::move( imgData ) );

		SheetData_ = std::make_unique<SheetData>();
		SheetData_->frameWidth = frameWidth;
		SheetData_->frameHeight = frameHeight;
		SheetData_->numRows = numRows;
		SheetData_->numCols = numCols;
		SheetData_->padding = padding;

		// Corrected code:
		SheetData_->sprites.resize( numRows ); // Resize the outer vector of rows.
		for ( auto &row : SheetData_->sprites )
		{
			row.resize( numCols ); // For each row, resize the inner vector of sprites.
		}
		// End of corrected code

		for ( int row = 0; row < numRows; ++row )
		{
			for ( int col = 0; col < numCols; ++col )
			{
				float x = padding.left + col * ( frameWidth + padding.hGap );
				float y = padding.top + row * ( frameHeight + padding.vGap );

				SDL_Surface *frameSurface = SDL_CreateSurfaceFrom(
					frameWidth,
					frameHeight,
					ImageData_->format,
					static_cast< char * >( ImageData_->pixels ) + ( ImageData_->pitch * static_cast< int >( y ) ) + ( SDL_BYTESPERPIXEL( ImageData_->format ) * static_cast< int >( x ) ),
					ImageData_->pitch );

				if ( frameSurface == nullptr )
				{
					throw errors::SDL3Error( "Unable to create surface for sprite frame", SDL_GetError() );
				}

				std::unique_ptr<ImageData> frameData = std::make_unique<ImageData>();
				frameData->pixels = frameSurface->pixels;
				frameData->width = frameSurface->w;
				frameData->height = frameSurface->h;
				frameData->pitch = frameSurface->pitch;
				frameData->format = frameSurface->format;

				SheetData_->sprites[ row ][ col ] = new Sprite( Renderer_ );
				SheetData_->sprites[ row ][ col ]->LoadImage( std::move( frameData ) );
			}
		}
	}

	void Spritesheet::LoadSheet( std::unique_ptr<ImageData> imgData, std::unique_ptr<SheetData> sheetData )
	{
		if ( imgData == nullptr || sheetData == nullptr )
		{
			throw std::invalid_argument( "Image data and sheet data cannot be null." );
		}

		Sprite::LoadImage( std::move( imgData ) );
		SheetData_ = std::move( sheetData );
	}

	void Spritesheet::Destroy()
	{
		Sprite::Destroy();
		if ( SheetData_ )
		{
			SheetData_->sprites.clear();
		}
		SheetData_.reset();
	}

	void Spritesheet::Render( float x, float y ) const
	{
		Sprite::Render( x, y );
	}

	void Spritesheet::Render( float x, float y, float w, float h ) const
	{
		Sprite::Render( x, y, w, h );
	}

	void Spritesheet::Render( SDL_FRect *dest ) const
	{
		Sprite::Render( dest );
	}

	void Spritesheet::RenderFrame( int row, int col, float x, float y ) const
	{
		if ( !IsLoaded() ) return;
		if ( row < 0 || row >= SheetData_->numRows || col < 0 || col >= SheetData_->numCols )
		{
			throw std::out_of_range( "Row or column index out of bounds." );
		}
		SheetData_->sprites[ row ][ col ]->Render( x, y );
	}

	void Spritesheet::RenderFrame( int row, int col, float x, float y, float w, float h ) const
	{
		if ( !IsLoaded() ) return;
		if ( row < 0 || row >= SheetData_->numRows || col < 0 || col >= SheetData_->numCols )
		{
			throw std::out_of_range( "Row or column index out of bounds." );
		}
		SheetData_->sprites[ row ][ col ]->Render( x, y, w, h );
	}

	void Spritesheet::RenderFrame( int row, int col, SDL_FRect *dest ) const
	{
		if ( !IsLoaded() ) return;
		if ( row < 0 || row >= SheetData_->numRows || col < 0 || col >= SheetData_->numCols )
		{
			throw std::out_of_range( "Row or column index out of bounds." );
		}
		SheetData_->sprites[ row ][ col ]->Render( dest );
	}

	const Spritesheet::SheetData *Spritesheet::GetSheetData() const
	{
		return SheetData_.get();
	}

	Spritesheet::SheetData::Padding Spritesheet::GetPadding() const
	{
		if ( SheetData_ == nullptr )
		{
			return { 0, 0, 0, 0, 0, 0 };
		}
		return SheetData_->padding;
	}

	float Spritesheet::GetPaddingTop() const
	{
		return GetPadding().top;
	}

	float Spritesheet::GetPaddingBottom() const
	{
		return GetPadding().bottom;
	}

	float Spritesheet::GetPaddingRight() const
	{
		return GetPadding().right;
	}

	float Spritesheet::GetPaddingLeft() const
	{
		return GetPadding().left;
	}

	float Spritesheet::GetHGap() const
	{
		return GetPadding().hGap;
	}

	float Spritesheet::GetVGap() const
	{
		return GetPadding().vGap;
	}

	float Spritesheet::GetFrameWidth() const
	{
		if ( SheetData_ == nullptr ) return 0;
		return SheetData_->frameWidth;
	}

	float Spritesheet::GetFrameHeight() const
	{
		if ( SheetData_ == nullptr ) return 0;
		return SheetData_->frameHeight;
	}

	int Spritesheet::GetNumRows() const
	{
		if ( SheetData_ == nullptr ) return 0;
		return SheetData_->numRows;
	}

	int Spritesheet::GetNumCols() const
	{
		if ( SheetData_ == nullptr ) return 0;
		return SheetData_->numCols;
	}

	const Spritesheet::SpriteArray Spritesheet::GetSprites() const
	{
		return SheetData_->sprites;
	}

	int Spritesheet::GetWidth() const
	{
		return Sprite::GetWidth();
	}

	int Spritesheet::GetHeight() const
	{
		return Sprite::GetHeight();
	}

	const Sprite::ImageData *Spritesheet::GetImageData() const
	{
		return Sprite::GetImageData();
	}

	bool Spritesheet::IsLoaded() const
	{
		return Sprite::IsLoaded() && SheetData_ != nullptr;
	}

	void Spritesheet::SetRenderer( SDL_Renderer *renderer )
	{
		Sprite::SetRenderer( renderer );

		if ( SheetData_ )
		{
			for ( auto &row : SheetData_->sprites )
			{
				for ( auto &sprite : row )
				{
					if ( sprite )
					{
						sprite->SetRenderer( renderer );
					}
				}
			}
		}
	}
}