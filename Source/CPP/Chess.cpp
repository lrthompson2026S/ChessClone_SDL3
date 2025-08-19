#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_version.h>
#include <SDL3/SDL_video.h>
#include <cstdio>
#include <print>
#include "Board.hpp"
#include "Chess.hpp"
#include "SDL3Error.hpp"

namespace chessSDL3
{
	// Class Constructors and Destructors

	Chess::Chess() :
		Window_( nullptr ),
		Renderer_( nullptr ),
		IsRunning_( true ),
		GameBoard_( nullptr )
	{}

	Chess::~Chess()
	{
		Chess::Shutdown();
	}

	// Static Function Definitions

	Chess &Chess::GetInstance()
	{
		// The static variable is initialized only once, on the first call.
		// It's created on the stack and automatically destroyed when the program ends.
		static Chess instance;
		return instance;
	}

	void Chess::Init()
	{
		if ( !SDL_Init( SDL_INIT_FLAGS ) )
		{
			throw errors::SDL3Error( "Error: Initializing SDL failed", SDL_GetError() );
		}

		std::println( stdout, "Hello {}", SDL_GetRevision() );

		Chess::GetInstance().Window_ = SDL_CreateWindow( WINDOW_TITLE,
														 WINDOW_START_WIDTH, WINDOW_START_HEIGHT,
														 WINDOW_INIT_FLAGS );
		if ( !Chess::GetWindow() )
		{
			throw errors::SDL3Error( "Error: Creating SDL window failed", SDL_GetError() );
		}

		Chess::GetInstance().Renderer_ = SDL_CreateRenderer( Chess::GetWindow(), NULL );
		if ( !Chess::GetRenderer() )
		{
			throw errors::SDL3Error( "Error: Creating SDL renderer failed", SDL_GetError() );
		}
		SDL_SetRenderVSync( Chess::GetInstance().Renderer_, true );
		SDL_SetRenderDrawColor( Chess::GetInstance().Renderer_, 212, 165, 124, 255 );
		Chess::GetInstance().GameBoard_.SetRenderer( Chess::GetInstance().Renderer_ );
	}

	void Chess::Play()
	{
		while ( Chess::IsRunning() )
		{
			SDL_Event event;
			if ( SDL_WaitEvent( &event ) )
			{
				switch ( event.type )
				{
					case SDL_EVENT_QUIT:
						// End Main Loop
						Chess::GetInstance().IsRunning_ = false;
						break;
					case SDL_EVENT_WINDOW_RESIZED:
						// This event fires *after* the resize operation is complete.
					{
						int newWidth, newHeight;
						SDL_GetWindowSize( Chess::GetWindow(), &newWidth, &newHeight );

						SDL_Rect newViewport = { 0, 0, newWidth, newHeight };
						SDL_SetRenderViewport( Chess::GetRenderer(), &newViewport );
						Chess::GetGameBoard()->SetDirty( true );
						break;
					}
					default:
						Chess::GetGameBoard()->Update( event );
						break;
				}
			}

			Chess::GetGameBoard()->Render();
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
		return Chess::GetInstance().Window_;
	}

	SDL_Renderer *Chess::GetRenderer()
	{
		return Chess::GetInstance().Renderer_;
	}

	Board *Chess::GetGameBoard()
	{
		return &Chess::GetInstance().GameBoard_;
	}

	bool Chess::IsRunning()
	{
		return Chess::GetInstance().IsRunning_;
	}
}