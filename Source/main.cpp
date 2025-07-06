#include <SDL3/SDL_main.h>
#include "Chess.h"

int main( int argc, char **argv )
{
	Chess::Init();
	Chess::Play();
	Chess::Shutdown();
	
	return 0;
}