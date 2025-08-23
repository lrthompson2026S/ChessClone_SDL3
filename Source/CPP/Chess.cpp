#include <FenError.hpp>
#include <SDL3/SDL_error.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_version.h>
#include <SDL3/SDL_video.h>
#include <STBIError.hpp>
#include <cstdio>
#include <exception>
#include <iostream>
#include <print>
#include "Board.hpp"
#include "Chess.hpp"
#include "SDL3Error.hpp"

namespace chessSDL3
{
	constexpr SDL_InitFlags SDL_INIT_FLAGS{ SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS };
	constexpr SDL_WindowFlags WINDOW_INIT_FLAGS{ SDL_WINDOW_RESIZABLE | SDL_WINDOW_MAXIMIZED };
	constexpr int WINDOW_START_WIDTH{ 800 };
	constexpr int WINDOW_START_HEIGHT{ 800 };
	constexpr const char *WINDOW_TITLE{ "CHESS W/ SDL3" };
	constexpr struct RenderBackgroundColor
	{
		int r, g, b, a;

		constexpr RenderBackgroundColor( int r, int g, int b, int a ) :
			r( r ),
			g( g ),
			b( b ),
			a( a )
		{}
	} RENDER_BACKGROUND_COLOR{ 11, 9, 8, 255 }; // Off-Black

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

	int Chess::RunApp()
	{
		try
		{
			Chess::Init();
			Chess::Play();
			Chess::Shutdown();
		}
		catch ( const errors::SDL3Error &e )
		{
			// Catch and handle specific SDL errors
			std::cerr << e.what() << std::endl;
			Chess::Shutdown(); // Ensure no memory leaks on failure
			return 1;
		}
		catch ( const errors::STBIError &e )
		{
			// Catch and handle specific stb_image errors
			std::cerr << e.what() << std::endl;
			Chess::Shutdown(); // Ensure no memory leaks on failure
			return 1;
		}
		catch ( const errors::FenError &e )
		{
			// Catch and handle specific stb_image errors
			std::cerr << e.what() << std::endl;
			Chess::Shutdown(); // Ensure no memory leaks on failure
			return 1;
		}
		catch ( const std::exception &e )
		{
			// Catch any other standard exceptions
			std::cerr << "std::runtime_exception: " << e.what() << std::endl;
			Chess::Shutdown(); // Ensure no memory leaks on failure
			return 1;
		}
		catch ( ... )
		{
			// Catch any other unknown exceptions
			std::cerr << "Unknown exception occurred." << std::endl;
			Chess::Shutdown(); // Ensure no memory leaks on failure
			return 1;
		}

		return 0;
	}

	void Chess::Init()
	{
		// While Chess can be lazy loaded, ensure it happens as the "first" action
		Chess::GetInstance();

		if ( !SDL_Init( SDL_INIT_FLAGS ) )
		{
			throw errors::SDL3Error( "Error: Initializing SDL failed", SDL_GetError() );
		}

		std::println( stdout, "Hello {}", SDL_GetRevision() );

		Chess::GetInstance().Window_ = SDL_CreateWindow( WINDOW_TITLE,
														 WINDOW_START_WIDTH, WINDOW_START_HEIGHT,
														 WINDOW_INIT_FLAGS
		);
		if ( !Chess::GetWindow() )
		{
			throw errors::SDL3Error( "Error: Creating SDL window failed", SDL_GetError() );
		}

		Chess::GetInstance().Renderer_ = SDL_CreateRenderer( Chess::GetWindow(), NULL );
		if ( !Chess::GetRenderer() )
		{
			throw errors::SDL3Error( "Error: Creating SDL renderer failed", SDL_GetError() );
		}
		SDL_SetRenderVSync( Chess::GetRenderer(), true );
		SDL_SetRenderDrawColor( Chess::GetRenderer(),
								RENDER_BACKGROUND_COLOR.r, RENDER_BACKGROUND_COLOR.g, RENDER_BACKGROUND_COLOR.b,
								RENDER_BACKGROUND_COLOR.a
		);

		Chess::GetGameBoard()->SetRenderer( Chess::GetRenderer() );
		Chess::GetGameBoard()->UpdateRenderSizes();
		Chess::GetGameBoard()->LoadAssets();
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

						Chess::GetGameBoard()->UpdateRenderSizes();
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