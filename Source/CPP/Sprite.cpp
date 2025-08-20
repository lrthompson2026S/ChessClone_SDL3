#define STB_IMAGE_IMPLEMENTATION

#include <SDL3/SDL_error.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <SDL3Error.hpp>
#include <STB/stb_image.h>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>
#include "STBIError.hpp"
#include "Sprite.hpp"

namespace chessSDL3
{
	Sprite::Sprite() :
		//Initialize texture variables
		Texture_{ nullptr },
		Renderer_{ nullptr }
		// unique_ptr is default initialized to nullptr, so no need to explicitly initialize it
	{}

	Sprite::Sprite( SDL_Renderer *renderer ) :
		//Initialize texture variables
		Texture_{ nullptr },
		Renderer_{ renderer }
		// unique_ptr is default initialized to nullptr
	{}

	Sprite::~Sprite()
	{
		//Clean up texture
		Destroy();
	}

	void Sprite::LoadImage( std::string path )
	{
		Destroy();

		// Allocate new ImageData using a unique_ptr
		std::unique_ptr<ImageData> imageData = std::make_unique<ImageData>();

		int channels;
		imageData->pixels = stbi_load( path.c_str(), &imageData->width, &imageData->height, &channels, STBI_default );

		if ( imageData->pixels == nullptr )
		{
			throw errors::STBIError( "Unable to load image " + path, stbi_failure_reason() );
		}

		switch ( channels )
		{
			case STBI_rgb:
				imageData->format = SDL_PIXELFORMAT_RGB24;
				break;
			case STBI_rgb_alpha:
				imageData->format = SDL_PIXELFORMAT_RGBA32;
				break;
			default:
				// stbi_image_free is called by the throw helper in stb_image.h for failures
				throw errors::STBIError( "Unsupported number of channels: " + std::to_string( channels ) );
		}

		imageData->pitch = imageData->width * SDL_BYTESPERPIXEL( imageData->format );

		// Transfer ownership to the member variable
		ImageData_ = std::move( imageData );

		LoadImage();
	}

	void Sprite::LoadImage( void *pixels, int width, int height, int pitch, SDL_PixelFormat format )
	{
		Destroy();

		// Allocate new ImageData using a unique_ptr
		ImageData_ = std::make_unique<ImageData>( ImageData{
			pixels,
			width,
			height,
			pitch,
			format
												  } );

		LoadImage();
	}

	void Sprite::LoadImage( std::unique_ptr<ImageData> data )
	{
		Destroy();
		// The unique_ptr is moved, transferring ownership
		ImageData_ = std::move( data );
		LoadImage();
	}

	void Sprite::LoadImage()
	{
		if ( !Renderer_ )
		{
			throw std::invalid_argument( "Sprite Renderer_ cannot be null when loading image." );
		}
		if ( ImageData_ == nullptr ) return;

		SDL_Surface *loadedSurface = SDL_CreateSurfaceFrom( ImageData_->width, ImageData_->height, ImageData_->format, ImageData_->pixels, ImageData_->pitch );

		//Load surface
		if ( loadedSurface == nullptr )
		{
			ImageData_ = nullptr; // unique_ptr cleans up
			throw errors::SDL3Error( "Unable to create surface from image data", SDL_GetError() );
		}
		else
		{
			//Create texture from surface
			if ( Texture_ = SDL_CreateTextureFromSurface( Renderer_, loadedSurface ); Texture_ == nullptr )
			{
				ImageData_ = nullptr; // unique_ptr cleans up
				throw errors::SDL3Error( "Unable to create texture from loaded pixels!", SDL_GetError() );
			}
			else
			{
				//Get image dimensions
				ImageData_->width = loadedSurface->w;
				ImageData_->height = loadedSurface->h;
			}

			//Clean up loaded surface
			SDL_DestroySurface( loadedSurface );
		}
	}

	void Sprite::Destroy()
	{
		//Clean up texture
		SDL_DestroyTexture( Texture_ );
		Texture_ = nullptr;

		// The unique_ptr automatically handles deallocation
		ImageData_ = nullptr;
	}

	void Sprite::Render( float x, float y ) const
	{
		if ( !IsLoaded() ) return;

		SDL_FRect dest{ x, y, static_cast< float >( ImageData_->width ), static_cast< float >( ImageData_->height ) };
		Render( &dest );
	}

	void Sprite::Render( float x, float y, float w, float h ) const
	{
		if ( !IsLoaded() ) return;

		SDL_FRect dest{ x, y, w, h };
		Render( &dest );
	}

	void Sprite::Render( SDL_FRect *dest ) const
	{
		if ( !IsLoaded() ) return;

		SDL_RenderTexture( this->Renderer_, this->Texture_, nullptr, dest );
	}

	void Sprite::SetRenderer( SDL_Renderer *renderer )
	{
		if ( renderer == nullptr )
		{
			throw std::logic_error( "Attempted to set a null renderer for Sprite." );
		}

		if ( Renderer_ == renderer )
		{
			return;
		}

		Renderer_ = renderer;

		if ( Texture_ != nullptr )
		{
			SDL_DestroyTexture( Texture_ );
			Texture_ = nullptr;

			LoadImage();
		}
	}

	int Sprite::GetWidth() const
	{
		if ( ImageData_ == nullptr ) return 0;
		return ImageData_->width;
	}

	int Sprite::GetHeight() const
	{
		if ( ImageData_ == nullptr ) return 0;
		return ImageData_->height;
	}

	// This method now returns a raw pointer because unique_ptr cannot be copied
	// You might want to return a const reference or a const raw pointer instead
	const Sprite::ImageData *Sprite::GetImageData() const
	{
		return ImageData_.get();
	}

	bool Sprite::IsLoaded() const
	{
		return Texture_ != nullptr && ImageData_ != nullptr;
	}
}