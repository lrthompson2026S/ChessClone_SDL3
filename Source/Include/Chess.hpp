#ifndef CHESSSDL3_CHESS_H
#define CHESSSDL3_CHESS_H

#include <SDL3/SDL_init.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_video.h>
#include "Board.hpp"

namespace chessSDL3
{
	class Chess
	{
	public:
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
		Chess() : Window_( nullptr ), Renderer_( nullptr ), IsRunning_( true )
		{}
		// Destructor for cleanup
		~Chess();

		Chess( const Chess & ) = delete;
		Chess &operator=( const Chess & ) = delete;

		// SDL Init Flags
		static constexpr SDL_InitFlags SDL_INIT_FLAGS{ SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS };

		/* Window */

		// SDL Window Creation flags
		static constexpr SDL_WindowFlags WINDOW_INIT_FLAGS{ SDL_WINDOW_RESIZABLE };

		// Window Start Width
		static constexpr int WINDOW_START_WIDTH{ 720 };
		// Window Start Height
		static constexpr int WINDOW_START_HEIGHT{ 720 };

		// Window Min Width
		static constexpr int WINDOW_MIN_WIDTH{ 420 };
		// Window Min Height
		static constexpr int WINDOW_MIN_HEIGHT{ 420 };

		// Window Name
		static constexpr const char *WINDOW_TITLE{ "Chess.com Clone with SDL3" };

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

#endif // !CHESSSDL3_CHESS_H