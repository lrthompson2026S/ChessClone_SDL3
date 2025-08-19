#pragma once
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <memory>
#include <string>

namespace chessSDL3
{
	class Sprite
	{
	public:
		// Private nested class to encapsulate image data
		struct ImageData
		{
			void *pixels;
			int width;
			int height;
			int pitch;
			SDL_PixelFormat format;
		};

		//Initializes texture variables
		Sprite();
		Sprite( SDL_Renderer *renderer );

		//Cleans up texture variables
		~Sprite();

		//Loads texture from disk
		void LoadImage( std::string path );
		void LoadImage( void *pixels, int width, int height, int pitch, SDL_PixelFormat format );
		void LoadImage( std::unique_ptr<ImageData> data );

		//Cleans up texture
		void Destroy();

		// Draws the full texture at loaded size and specified position
		void Render( float x, float y ) const;
		// Draws the full texture at specified size and position
		void Render( float x, float y, float w, float h ) const;
		// Draws the full texture to the specified rect
		void Render( SDL_FRect *dest ) const;

		//Gets texture attributes
		int GetWidth() const;
		int GetHeight() const;
		const ImageData *GetImageData() const;
		bool IsLoaded() const;

		void SetRenderer( SDL_Renderer *renderer );
	protected:
		void LoadImage();

		//Contains texture data
		SDL_Texture *Texture_;
		SDL_Renderer *Renderer_;

		// Image data is now a pointer
		std::unique_ptr<ImageData> ImageData_;
	};
}