#include <SDL3/SDL_main.h>
#include "Chess.h"
#include <iostream>

int main( int argc, char **argv )
{
	Chess::Init();
	Chess::Play();
	Chess::Shutdown();

	std::cin.get();
	
	return 0;
}