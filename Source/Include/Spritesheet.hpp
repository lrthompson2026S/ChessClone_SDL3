#pragma once
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <memory>
#include <string>
#include <vector>
#include "Sprite.hpp"

namespace chessSDL3
{
	class Spritesheet : protected Sprite
	{

	public:
		using SpriteArray = std::vector<std::vector<Sprite *>>;
		struct SheetData
		{
			SpriteArray sprites;
			float frameWidth, frameHeight;
			int numRows, numCols;

			struct Padding
			{
				float top, bottom;
				float left, right;
				float hGap, vGap;
			} padding;
		};

		//Initializes texture variables
		Spritesheet();
		Spritesheet( SDL_Renderer *renderer );

		//Cleans up texture variables
		~Spritesheet();

		//Loads texture from disk
		void LoadSheet( std::string path,
						float frameWidth, float frameHeight, int numRows, int numCols,
						SheetData::Padding padding = { 0,0,0,0,0,0 }
		);
		void LoadSheet( std::string path,
						std::unique_ptr<SheetData> sheetData
		);
		void LoadSheet( void *pixels, int width, int height, int pitch, SDL_PixelFormat format,
						float frameWidth, float frameHeight, int numRows, int numCols,
						SheetData::Padding padding = { 0,0,0,0,0,0 }
		);
		void LoadSheet( void *pixels, int width, int height, int pitch, SDL_PixelFormat format,
						std::unique_ptr<SheetData> sheetData
		);
		void LoadSheet( std::unique_ptr<ImageData> data,
						float frameWidth, float frameHeight, int numRows, int numCols,
						SheetData::Padding padding = { 0,0,0,0,0,0 }
		);
		void LoadSheet( std::unique_ptr<ImageData> imgData,
						std::unique_ptr<SheetData> sheetData
		);

		//Cleans up texture
		void Destroy();

		// Draws the full sheet texture at loaded size and specified position
		void Render( float x, float y ) const;
		// Draws the full sheet texture at specified size and position
		void Render( float x, float y, float w, float h ) const;
		// Draws the full sheet texture to the specified rect
		void Render( SDL_FRect *dest ) const;

		// Draws the frame texture at loaded size and specified position
		void RenderFrame( int row, int col, float x, float y ) const;
		// Draws the frame texture at specified size and position
		void RenderFrame( int row, int col, float x, float y, float w, float h ) const;
		// Draws the frame texture to the specified rect
		void RenderFrame( int row, int col, SDL_FRect *dest ) const;

		const SheetData *GetSheetData() const;

		SheetData::Padding GetPadding() const;
		float GetPaddingTop() const;
		float GetPaddingBottom() const;
		float GetPaddingRight() const;
		float GetPaddingLeft() const;
		float GetHGap() const;
		float GetVGap() const;

		float GetFrameWidth() const;
		float GetFrameHeight() const;

		int GetNumRows() const;
		int GetNumCols() const;

		const SpriteArray GetSprites() const;

		//Gets full sheet texture attributes
		int GetWidth() const;
		//Gets full sheet texture attributes
		int GetHeight() const;
		//Gets full sheet texture attributes
		const ImageData *GetImageData() const;
		//Gets full sheet texture attributes
		bool IsLoaded() const;

		void SetRenderer( SDL_Renderer *renderer );

	private:
		std::unique_ptr<SheetData> SheetData_;
	};
}