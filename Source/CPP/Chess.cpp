#include "Chess.h"
#include <SDL3/SDL.h>
#include <print>
#include <stdio.h>
#include <stdlib.h>

Chess *Chess::Instance_ = new Chess();

void Chess::Init()
{
	if ( !SDL_Init( SDL_INIT_FLAGS ) )
	{
		std::println( stderr, "Error: Initializing SDL failed | {}", SDL_GetError() );
		std::exit( EXIT_FAILURE );
	}

	std::println( stdout, "Hello {}", SDL_GetRevision() );

	Chess::Instance_->Window_ = SDL_CreateWindow( WINDOW_TITLE,
												  WINDOW_START_WIDTH, WINDOW_START_HEIGHT,
												  WINDOW_INIT_FLAGS );

	if ( !Chess::Instance_->Window_ )
	{
		std::println( stderr, "Error: Creating SDL window failed | {}", SDL_GetError() );
		std::exit( EXIT_FAILURE );
	}
	SDL_SetWindowMinimumSize( Chess::Instance_->Window_, WINDOW_MIN_WIDTH, WINDOW_MIN_HEIGHT );
	SDL_SetWindowAspectRatio( Chess::Instance_->Window_, WINDOW_ASPECT_RATIO, WINDOW_ASPECT_RATIO );
}

void Chess::Play()
{
	while ( Chess::IsRunning() )
	{
		SDL_Event event;
		while ( SDL_PollEvent( &event ) )
		{
			if ( event.type == SDL_EVENT_QUIT )
			{
				Chess::Instance_->IsRunning_ = false;
				break;
			}
		}
	}
}

void Chess::Shutdown()
{
	SDL_DestroyWindow( Chess::Instance_->Window_ );
	SDL_Quit();
}

SDL_Window *Chess::GetWindow()
{
	return Chess::Instance_->Window_;
}

bool Chess::IsRunning()
{
	return Chess::Instance_->IsRunning_;
}
