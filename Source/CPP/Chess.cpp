#include "Chess.h"
#include <print>
#include <vector>

namespace ChessClone_SDL3
{
	Chess Chess::Instance_;
	Chess *Chess::GetInstance()
	{
		return &Chess::Instance_;
	}

	void Chess::Init()
	{
		if ( !SDL_Init( SDL_INIT_FLAGS ) )
		{
			std::println( stderr, "Error: Initializing SDL failed | {}", SDL_GetError() );
			std::exit( EXIT_FAILURE );
		}

		std::println( stdout, "Hello {}", SDL_GetRevision() );

		Chess::GetInstance()->Window_ = SDL_CreateWindow( WINDOW_TITLE,
														  WINDOW_START_WIDTH, WINDOW_START_HEIGHT,
														  WINDOW_INIT_FLAGS );
		if ( !Chess::GetWindow() )
		{
			std::println( stderr, "Error: Creating SDL window failed | {}", SDL_GetError() );
			std::exit( EXIT_FAILURE );
		}

		Chess::GetInstance()->Renderer_ = SDL_CreateRenderer( Chess::GetWindow(), NULL );
		if ( !Chess::GetRenderer() )
		{
			std::println( stderr, "Error: Creating SDL renderer failed | {}", SDL_GetError() );
			std::exit( EXIT_FAILURE );
		}

		Chess::GetInstance()->GameBoard_;
	}

	void Chess::Play()
	{
		while ( Chess::IsRunning() )
		{
			std::vector<SDL_Event> eventList;
			SDL_Event event;
			while ( SDL_PollEvent( &event ) )
			{
				switch ( event.type )
				{
					case SDL_EVENT_QUIT:
						// End Main Loop
						Chess::GetInstance()->IsRunning_ = false;
						break;
					case SDL_EVENT_WINDOW_MAXIMIZED:
						// Restore the window if it tries to maximize
						SDL_RestoreWindow( Chess::GetWindow() );
						break;
					case SDL_EVENT_MOUSE_BUTTON_DOWN:
						eventList.push_back( event );
				}
			}

			Chess::GetGameBoard()->Update( eventList );
			Chess::GetGameBoard()->Render( Chess::GetRenderer() );
		}
	}

	void Chess::Shutdown()
	{
		SDL_DestroyWindow( Chess::GetWindow() );
		SDL_DestroyRenderer( Chess::GetRenderer() );
		SDL_Quit();
	}

	SDL_Window *Chess::GetWindow()
	{
		return Chess::Instance_.Window_;
	}

	SDL_Renderer *Chess::GetRenderer()
	{
		return Chess::Instance_.Renderer_;
	}

	Board *Chess::GetGameBoard()
	{
		return &Chess::Instance_.GameBoard_;
	}

	bool Chess::IsRunning()
	{
		return Chess::Instance_.IsRunning_;
	}
}