#include <SDL3/SDL_main.h>
#include <SDL3/SDL_main_impl.h>
#include "Chess.hpp"

// Include Board.h to access Board and FenError

using namespace chessSDL3;

int main( int argc, char **argv )
{
	Chess::Init();
	Chess::Play();
	Chess::Shutdown();

	return 0;
}