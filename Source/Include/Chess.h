#ifndef CHESS_H
#define CHESS_H

#include "SDL3/SDL.h"
#include <string>

class Chess
{
public:
	static void Init();
	static void Play();
	static void Shutdown();

	static SDL_Window *GetWindow();
	static bool IsRunning();

private:
	static Chess *Instance_;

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

	// Window Aspect Ratio
	static constexpr float WINDOW_ASPECT_RATIO{ 1.0f };

	// Window Name
	static constexpr const char *WINDOW_TITLE{ "Chess.com Clone with SDL3" };

	// SDL Window instance
	SDL_Window *Window_{ nullptr };

	/* Game State */

	bool IsRunning_{ true };
};

#endif // !CHESS_H