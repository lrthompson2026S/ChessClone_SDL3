#include <SDL3/SDL_main.h>
#include <SDL3/SDL_main_impl.h>
#include <exception>
#include <iostream>
#include "Chess.hpp"
#include "FenError.hpp"
#include "SDL3Error.hpp"
#include "STBIError.hpp"

using namespace chessSDL3;

int main( int argc, char **argv )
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
		return 1;
	}
	catch ( const errors::STBIError &e )
	{
		// Catch and handle specific stb_image errors
		std::cerr << e.what() << std::endl;
		return 1;
	}
	catch ( const errors::FenError &e )
	{
		// Catch and handle specific stb_image errors
		std::cerr << e.what() << std::endl;
		return 1;
	}
	catch ( const std::exception &e )
	{
		// Catch any other standard exceptions
		std::cerr << e.what() << std::endl;
		return 1;
	}
	catch ( ... )
	{
		// Catch any other unknown exceptions
		std::cerr << "Unknown exception occurred." << std::endl;
		return 1;
	}

	return 0;
}