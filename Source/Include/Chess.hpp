#pragma once

#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include "Board.hpp"

namespace chessSDL3
{
	class Chess
	{
	public:
		// Runs the Chess game application
		static int RunApp();
		// Initializes the Chess game
		static void Init();
		// Runs the main loop of the Chess game
		static void Play();
		// Shuts down and cleans up the Chess game
		static void Shutdown();
		// Returns the singleton instance of the Chess game
		static Chess &GetInstance();
		// Returns the Main Window of the Chess game
		static SDL_Window *GetWindow();
		// Returns the SDL Renderer of the Chess game
		static SDL_Renderer *GetRenderer();
		// Returns the Board of the Chess game
		static Board *GetGameBoard();
		// Returns if the Chess game is running
		static bool IsRunning();
	private:
		/* Singleton Enforcement */
		// Private constructor for the singleton pattern
		Chess();
		// Destructor for cleanup
		~Chess();

		Chess( const Chess & ) = delete;
		Chess &operator=( const Chess & ) = delete;

		// Background color for letter/pillarboxing
		struct RenderBackgroundColor
		{
			int r, g, b, a;

			constexpr RenderBackgroundColor( int r, int g, int b, int a ) :
				r( r ),
				g( g ),
				b( b ),
				a( a )
			{}
		};

		// SDL Window instance
		SDL_Window *Window_;

		// SDL Renderer instance;
		SDL_Renderer *Renderer_;

		/* Game State */

		// Is the chess game running
		bool IsRunning_;

		Board GameBoard_;
	};
}