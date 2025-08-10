#include <SDL3/SDL_main.h>
#include <SDL3/SDL_main_impl.h>
#include <exception>
#include <iostream>
#include <string>
#include <vector>
#include "Board.hpp"
#include "FenError.hpp"
#include "Types.hpp"

// This main function is for testing your Board class's FEN parsing.
// Compile this with your Board.cpp, Types.cpp, and errors.cpp (if they exist as separate files).
// Example compilation (assuming g++):
// g++ main.cpp Board.cpp Types.cpp errors.cpp -o fen_test
using namespace chessSDL3;

int main( int argc, char **argv )
{
	// Define a few FEN strings to test
	std::vector<std::string> testFens = {
		// --- Valid FENs: Standard Positions ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Standard starting position
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1", // Standard, Black's turn
		"r3k2r/p1ppqpb1/bn2pnp1/3PN3/1p2P3/2N2Q1p/PPPBBPPP/R3K2R b KQkq - 0 1", // Complex position (from your example)
		"8/8/8/8/8/8/8/8 w - - 0 1", // Empty board
		"4k3/8/8/8/8/8/8/4K3 w - - 0 1", // Kings only
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kk - 0 1", // Custom castling rights Kk
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Qq - 0 1", // Custom castling rights Qq
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQ - 0 1", // Custom castling rights KQ
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w kq - 0 1", // Custom castling rights kq
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kq - 0 1", // Custom castling rights Kq
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Qk - 0 1", // Custom castling rights Qk
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 0 1", // No castling rights
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e3 0 1", // En passant square e3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq a6 0 1", // En passant square a6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 10 25", // Different clocks
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 100", // High full move clock
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 50 1", // High half move clock
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 99 1", // Max half move clock (for 50-move rule)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 999", // High full move clock
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Start, White to move
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1", // Start, Black to move
		"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2", // e4, e5, White to move, en passant possible
		"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR b KQkq d6 0 2", // e4, e5, Black to move, en passant possible (invalid target d6)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kkq - 0 1", // Castling: White king, Black king/queen
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQq - 0 1", // Castling: White king/queen, Black queen
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w K - 0 1", // Castling: White king only
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w q - 0 1", // Castling: Black queen only
		"8/8/8/8/8/8/PPPPP2P/RNBQKBNR w KQkq - 0 1", // Board with missing pawns
		"rnbqkbnr/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Board with missing ranks
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Board with mostly empty ranks
		"7k/8/8/8/8/8/8/7K w - - 0 1", // Kings at opposite corners
		"rnbq1bnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Missing bishop
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1", // Starting position, black to move
		"rnbqkbnr/pppppppp/8/8/4P3/8/PPPP1PPP/RNBQKBNR b KQkq e3 0 1", // After 1. e4
		"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2", // After 1. e4 e5
		"rnbqkbnr/ppp1pppp/8/3p4/8/8/PPPPPPPP/RNBQKBNR w KQkq d6 0 1", // After 1... d5
		"rnbqkbnr/pppp1ppp/8/4p3/4P3/8/PPPP1PPP/RNBQKBNR w KQkq e6 0 2", // After 1. e4 e5
		"8/8/8/8/2B5/8/8/K7 w - - 0 1", // King and Bishop
		"8/8/8/8/2N5/8/8/K7 w - - 0 1", // King and Knight
		"8/8/8/8/2R5/8/8/K7 w - - 0 1", // King and Rook
		"8/8/8/8/2Q5/8/8/K7 w - - 0 1", // King and Queen
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // No white king
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // No black king
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Two white kings (invalid)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Two black kings (invalid)
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // More than 8 pawns (invalid)
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Less than 8 pawns (valid, but unusual)

		// --- Valid FENs: Edge Cases & Less Common Scenarios ---
		"8/8/8/8/8/8/k7/KB6 w - - 0 1", // Checkmate position example
		"1Q6/8/8/8/8/8/8/K7 w - - 0 1", // Checkmate with a single queen
		"7k/PP6/8/8/8/8/pppppp1p/K7 w - - 0 1", // End game with many pawns
		"8/8/8/8/8/8/7R/K6R w - - 0 1", // Rook on a1 and h1
		"8/8/8/8/8/8/7r/k6r w - - 0 1", // Rook on a8 and h8
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Fully packed board
		"rnbqkbnr/p1pppppp/8/8/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0 1", // Missing a pawn
		"rnbqkbnr/p2p1ppp/8/8/8/8/PPPP1PPP/RNBQKBNR w KQkq - 0 1", // Two missing pawns
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 99 99", // Max clocks
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq e3 10 20", // All fields different
		"R3K2R/P1PPQPB1/BN2PNP1/3PN3/1P2P3/2N2Q1P/PPPBBPPP/R3K2R w KQkq - 0 1", // All white pieces (unrealistic)
		"r3k2r/p1ppqpb1/bn2pnp1/3pn3/1p2p3/2n2q1p/pppbbppp/r3k2r b KQkq - 0 1", // All black pieces (unrealistic)
		"8/8/8/8/8/8/8/8 w - - 0 1", // Truly empty board
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Only white pieces, no king
		"rnbqkbnr/pppppppp/8/8/8/8/8/8 b KQkq - 0 1", // Only black pieces, no king
		"8/8/8/8/8/8/4k3/4K3 w - - 0 1", // Kings touching (invalid in real game, valid FEN)
		"8/8/8/8/8/8/4k3/4K3 b - - 0 1", // Kings touching, black to move
		"8/8/8/8/8/8/5P2/4K3 w - - 0 1", // White pawn on 7th rank
		"8/5p2/8/8/8/8/8/4k3 b - - 0 1", // Black pawn on 2nd rank
		"8/2Q5/8/8/8/8/8/K7 w - - 0 1", // Queen and king
		"8/2q5/8/8/8/8/8/k7 b - - 0 1", // Queen and king
		"8/2R5/8/8/8/8/8/K7 w - - 0 1", // Rook and king
		"8/2r5/8/8/8/8/8/k7 b - - 0 1", // Rook and king
		"8/2B5/8/8/8/8/8/K7 w - - 0 1", // Bishop and king
		"8/2b5/8/8/8/8/8/k7 b - - 0 1", // Bishop and king
		"8/2N5/8/8/8/8/8/K7 w - - 0 1", // Knight and king
		"8/2n5/8/8/8/8/8/k7 b - - 0 1", // Knight and king
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq h6 0 1", // En passant on h6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq g3 0 1", // En passant on g3

		// --- Invalid FENs: Piece Placement (Rank) ---
		"rnbqkbnr/pppppppp/9/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Too many empty squares (9)
		"rnbqkbnr/pppppppp/0/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Zero empty squares (0)
		"rnbqkbnr/pppppppp/R/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Piece in empty square count
		"rnbqkbnr/pppppppp/1P/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Piece and number combined
		"rnbqkbnr/pppppppp/rnbqkbnr/pppppppp/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Rank too long
		"rnbqkbnr/pppppppp/rnbqkbn/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Rank too short
		"rnbqkbnr/pppppppp/RNBQKBNR/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Mixed case in rank (R,B,N,Q,K,P are upper, r,b,n,q,k,p are lower)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBnR w KQkq - 0 1", // Invalid: Lowercase K
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/rnbqkbnr w KQkq - 0 1", // Invalid: Lowercase RBNQK

		// --- Invalid FENs: Piece Placement (General) ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBN w KQkq - 0 1", // Invalid: Missing a piece in a rank
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Missing a pawn in a rank (P)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Missing a pawn in a rank (P)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Missing a pawn in a rank (p)
		"K1K1K1K1/8/8/8/8/8/8/8 w - - 0 1", // Invalid: Too many kings
		"8/8/8/8/8/8/8/k1k1k1k1 w - - 0 1", // Invalid: Too many kings
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: White pawn on rank 1
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Black pawn on rank 8
		"PPP/PPP/PPP/PPP/PPP/PPP/PPP/PPP w - - 0 1", // Invalid: Too many ranks (not 8)
		"K/8/8/8/8/8/8/8 w - - 0 1", // Invalid: Too few ranks (not 8)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid character in piece placement
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Another invalid char

		// --- Invalid FENs: Active Color ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR x KQkq - 0 1", // Invalid: Active color not 'w' or 'b'
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR W KQkq - 0 1", // Invalid: Active color uppercase 'W'
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR B KQkq - 0 1", // Invalid: Active color uppercase 'B'

		// --- Invalid FENs: Castling Availability ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KRQkq - 0 1", // Invalid: Duplicate castling right
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KqQk - 0 1", // Invalid: Disordered castling rights
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w X - 0 1", // Invalid: Unknown castling character
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kkk - 0 1", // Invalid: Too many kingside castling rights (k twice)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w k - 0 1", // Valid: lowercase k
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w q - 0 1", // Valid: lowercase q
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkqQ - 0 1", // Invalid: Too many castling characters

		// --- Invalid FENs: En Passant Target Square ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e9 0 1", // Invalid: En passant square out of bounds (e9)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq i3 0 1", // Invalid: En passant square invalid file (i)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq 93 0 1", // Invalid: En passant square invalid rank (9)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e 0 1", // Invalid: Incomplete en passant square
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq E3 0 1", // Invalid: En passant square uppercase
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq xd 0 1", // Invalid: random chars for en passant
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq e3s 0 1", // Invalid: Extra chars in en passant

		// --- Invalid FENs: Halfmove Clock ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - a 1", // Invalid: Halfmove clock not a number
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - -1 1", // Invalid: Halfmove clock negative
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 1000 1", // Invalid: Halfmove clock too high (usually max 99 for 50-move rule)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 1.5 1", // Invalid: Halfmove clock not integer

		// --- Invalid FENs: Fullmove Number ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 a", // Invalid: Fullmove number not a number
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 -1", // Invalid: Fullmove number negative
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 0", // Invalid: Fullmove number zero (must be >= 1)
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1.5", // Invalid: Fullmove number not integer

		// --- Invalid FENs: Structure and Missing Fields ---
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0", // Invalid: Missing fullmove number
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq -", // Invalid: Missing fullmove number and halfmove clock
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq", // Invalid: Missing en passant, halfmove, fullmove
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w", // Invalid: Missing castling, en passant, halfmove, fullmove
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR", // Invalid: Only board state
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 extra", // Invalid: Extra field at end
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR  w KQkq - 0 1", // Invalid: Double space
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1 ", // Invalid: Trailing space
		" rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Invalid: Leading space
		"", // Invalid: Empty string
		" ", // Invalid: Space string
		"///// w - - 0 1", // Invalid: Too few ranks (5)
		"//////// w - - 0 1", // Invalid: Too many rank separators (9 ranks implied)

		// --- Invalid FENs: Piece Counts & Positions ---
		// More than 8 pawns of a color
		"PPPPPPPPP/8/8/8/8/8/8/8 w - - 0 1", // Invalid: 9 white pawns
		"ppppppppp/8/8/8/8/8/8/8 b - - 0 1", // Invalid: 9 black pawns

		// Pawns on 1st or 8th rank
		"P7/8/8/8/8/8/8/8 w - - 0 1", // Invalid: White pawn on 8th rank
		"8/8/8/8/8/8/8/p7 b - - 0 1", // Invalid: Black pawn on 1st rank

		// Too many pieces of a type (e.g., more than 2 knights + promoted)
		"NNNNNNNN/8/8/8/8/8/8/8 w - - 0 1", // Invalid: Too many knights
		"BBBBBBBB/8/8/8/8/8/8/8 w - - 0 1", // Invalid: Too many bishops
		"RRRRRRRR/8/8/8/8/8/8/8 w - - 0 1", // Invalid: Too many rooks
		"QQQQQQQQ/8/8/8/8/8/8/8 w - - 0 1", // Invalid: Too many queens

		// Missing kings
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKB1R w KQkq - 0 1", // Invalid: No white king
		"1nbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR b KQkq - 0 1", // Invalid: No black king

		// Both kings in check (invalid game state, but valid FEN structure)
		"R3K2R/1PPpQPB1/BN2PNP1/3PN3/1P2P3/2N2Q1P/PPPBBPPP/R3K2R w KQkq - 0 1", // Example where both kings would be in check if these were real pieces.
		"8/8/8/8/8/8/r1k1r3/K7 w - - 0 1", // Black king in check from two rooks, white king in check from one.

		// --- Complex / Unusual Valid FENs ---
		"8/8/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1", // Only white pieces, full set
		"rnbqkbnr/pppppppp/8/8/8/8/8/8 b KQkq - 0 1", // Only black pieces, full set
		"7k/8/8/8/8/8/8/K7 w - - 0 1", // Kings far apart
		"rnbq1rk1/pp1P1ppp/2p1p3/3p4/4P3/P1N1BN2/1PP2PPP/R2QKB1R b KQ - 0 7", // A game in progress
		"r4rk1/1ppq1ppp/p1n1bn2/3p4/P2P4/1PN1PN2/2PBBPPP/R2Q1RK1 b - - 0 9", // Another game in progress
		"8/8/8/8/8/2K5/2p5/1k6 w - - 0 1", // Pawn close to promotion
		"8/8/8/8/8/8/2P5/2K5 w - - 0 1", // Single white pawn
		"8/8/8/8/8/8/2p5/2k5 b - - 0 1", // Single black pawn
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Kq - 0 1", // white K, black q castling
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w Qk - 0 1", // white Q, black k castling
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w - - 99 9999", // Max clocks, no castling
		"8/8/8/8/8/8/7P/7K w - - 0 1", // King and pawn
		"8/8/8/8/8/8/7p/7k b - - 0 1", // King and pawn
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq f3 0 1", // en passant f3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq g6 0 1", // en passant g6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq c3 0 1", // en passant c3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq d3 0 1", // en passant d3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq f6 0 1", // en passant f6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq g3 0 1", // en passant g3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq c6 0 1", // en passant c6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq d6 0 1", // en passant d6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq b3 0 1", // en passant b3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq h3 0 1", // en passant h3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq b6 0 1", // en passant b6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq h6 0 1", // en passant h6
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq a3 0 1", // en passant a3
		"rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq a6 0 1", // en passant a6
	};

	for ( size_t i = 0; i < testFens.size(); ++i )
	{
		const std::string &fen = testFens[ i ];
		std::cout << "--- Testing FEN " << ( i + 1 ) << ": \"" << fen << "\" ---" << std::endl;
		try
		{
			chessSDL3::Board board( fen );
			std::cout << "FEN parsed successfully!" << std::endl;

			std::cout << "Board state:" << std::endl;
			std::cout << board.ToString() << std::endl;

			std::cout << "Board as FEN:" << std::endl;
			std::cout << board.ToFenString() << std::endl << std::endl;

			// Print other parsed details
			std::cout << "Active side: " << ( board.GetCurrentSide() == types::Color::White ? "White" : "Black" ) << std::endl;

			std::cout << "Castling Rights: ";
			unsigned char castlingRights = board.GetCastlingRights();
			if ( castlingRights == 0b0000 )
			{
				std::cout << "-";
			}
			else
			{
				if ( castlingRights & Board::WHITE_KINGSIDE_PERMISSION ) std::cout << "K";
				if ( castlingRights & Board::WHITE_QUEENSIDE_PERMISSION ) std::cout << "Q";
				if ( castlingRights & Board::BLACK_KINGSIDE_PERMISSION ) std::cout << "k";
				if ( castlingRights & Board::BLACK_QUEENSIDE_PERMISSION ) std::cout << "q";
			}
			std::cout << std::endl;

			std::cout << "En Passant Square: ";
			types::Square epSquare = board.GetEnPassantSquare();
			if ( epSquare == types::Square::None )
			{
				std::cout << "-";
			}
			else
			{
				int square_index = 0;
				if ( epSquare != Square::None )
				{
					// This loop finds the index of the least significant set bit.
					// This is equivalent to __builtin_ctzll (for GCC/Clang) or _BitScanForward64 (for MSVC)
					unsigned long long temp_epSquare = static_cast< unsigned long long >( epSquare );
					while ( ( ( temp_epSquare >> square_index ) & 1 ) == 0 )
					{
						square_index++;
					}
				}
				else
				{
					// If epSquare is Square::None, it means no en passant target.
					// You should probably handle this case by printing "-" or similar.
					std::cout << "-";
					return -1; // Exit the function or skip further processing for epSquare
				}

				// Now, use the 0-63 square_index for rank and file calculations
				int rank = ( square_index / 8 ) + 1; // 0-indexed squares, rank 1-8
				int file = ( square_index % 8 );     // 0-indexed files, file 0-7

				std::cout << static_cast< char >( 'a' + file ) << rank;
			}
			std::cout << std::endl;

			std::cout << "Half Move Clock: " << board.GetHalfMoveClock() << std::endl;
			std::cout << "Full Move Clock: " << board.GetFullMoveClock() << std::endl;

		}
		catch ( const errors::FenError &e )
		{
			std::cerr << "FEN Parsing Error: " << e.what() << std::endl;
		}
		catch ( const std::exception &e )
		{
			std::cerr << "General Error: " << e.what() << std::endl;
		}
		std::cout << std::endl; // Separator for readability
	}

	return 0;
}