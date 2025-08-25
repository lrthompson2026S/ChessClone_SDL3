
extern "C" {
#include "mtwister.h" // or mtwister.h if you have one
}
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <vector>
#include "../Types.hpp"

#include <iostream>

using namespace chessSDL3::types;

constexpr long long MAX_TRIES_PER_SEED{ 500000 };

	// A value to indicate an empty slot in the temporary hash table used for
	// collision detection during magic number search.
	// Using ~0ULL (all bits set) as a sentinel, assuming no valid blocker subset
	// will ever be all ones.
constexpr bitboard INVALID_SUBSET_SENTINEL{ ~0ULL };

// Maximum number of set bits in a rook mask (e.g., A1 has 14 relevant squares, but central squares like D4 are 12)
constexpr int MAX_ROOK_SET_BITS{ 12 };
   // Maximum number of set bits in a bishop mask (e.g., D4 is 9)
constexpr int MAX_BISHOP_SET_BITS{ 9 };

// Maximum size for the attack table for all squares for rooks.
// For a square with 12 relevant bits, 2^12 = 4096 entries. 64 squares * 4096 = 262144.
#define MAX_ROOK_ATTACKS_TABLE_SIZE (64 * (1 << MAX_ROOK_SET_BITS))
// Maximum size for the attack table for all squares for bishops.
// For a square with 9 relevant bits, 2^9 = 512 entries. 64 squares * 512 = 32768.
#define MAX_BISHOP_ATTACKS_TABLE_SIZE (64 * (1 << MAX_BISHOP_SET_BITS))

	// Global arrays to store the generated attack tables and their start indices.
	// These are static to ensure they are initialized once and persist throughout the program.
static bitboard rook_attack_tables[ MAX_ROOK_ATTACKS_TABLE_SIZE ];
static int rook_attack_table_start_indices[ 64 ]; // Stores the starting index for each square's attack table

static bitboard bishop_attack_tables[ MAX_BISHOP_ATTACKS_TABLE_SIZE ];
static int bishop_attack_table_start_indices[ 64 ]; // Stores the starting index for each square's attack table

static MTRand mtrand;

bitboard get_random_ull();
bitboard get_random_sparse_ull();
void generate_masks( bitboard rook_masks[ 64 ], bitboard bishop_masks[ 64 ] );
void find_magics( const bitboard masks[ 64 ], const char *piece_type,
				  bitboard magics_out[ 64 ], int shifts_out[ 64 ] );
bitboard generate_valid_moves_rook( int square, bitboard subset );
void generate_lookup_table_rook( const bitboard masks[ 64 ], const bitboard magics[ 64 ], const int shifts[ 64 ],
								 bitboard attack_tables_out[ MAX_ROOK_ATTACKS_TABLE_SIZE ],
								 int attack_table_indices_out[ 64 ] );
bitboard generate_valid_moves_bishop( int square, bitboard subset );
void generate_lookup_table_bishop( const bitboard masks[ 64 ], const bitboard magics[ 64 ], const int shifts[ 64 ],
								   bitboard attack_tables_out[ MAX_BISHOP_ATTACKS_TABLE_SIZE ],
								   int attack_table_indices_out[ 64 ] );
void write_cpp_headers_to_file( const bitboard rook_masks[ 64 ], const bitboard rook_magics[ 64 ], const int rook_shifts[ 64 ],
								const bitboard bishop_masks[ 64 ], const bitboard bishop_magics[ 64 ], const int bishop_shifts[ 64 ] );
void print_bitboard( bitboard bb );

// Generates a random 64-bit unsigned long.
bitboard get_random_ull()
{
	return ( bitboard ) genRandLong( &mtrand ) | ( ( bitboard ) genRandLong( &mtrand ) << 32 );
}

// Generates a random 64-bit unsigned long with sparse bits.
bitboard get_random_sparse_ull()
{
	return get_random_ull() & get_random_ull() & get_random_ull();
}

/**
 * @brief Generates rook and bishop attack masks for all 64 squares on a chessboard.
 *
 * This function calculates, for each square 's' (0-63), a bitboard mask
 * representing all squares that a rook or bishop could potentially move to
 * *before* hitting an edge or another piece. These are often called
 * "blocker" masks as they include squares that could be occupied by blocking pieces,
 * but do not include the edge squares themselves.
 *
 * @param rook_masks A pointer to an array of 64 bitboards.
 * The function will populate this array with rook masks.
 * @param bishop_masks A pointer to an array of 64 bitboards.
 * The function will populate this array with bishop masks.
 */
void generate_masks( bitboard rook_masks[ 64 ], bitboard bishop_masks[ 64 ] )
{
// Iterate through all 64 squares of the chessboard (0 to 63)
	for ( int s = 0; s < 64; s++ )
	{
// Calculate the rank (row) and file (column) of the current square 's'
		int s_rank = s / 8; // Integer division gives the rank (0-7)
		int s_file = s % 8; // Modulo gives the file (0-7)

		// Initialize the current bitboard for rook moves for square 's'
		rook_masks[ s ] = 0ULL; // Use 0ULL to explicitly denote unsigned long long

		// --- Rook Masking ---

		// Going up (increasing rank)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps up would exceed the board boundaries (rank 7)
			if ( s_rank + i > 7 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s + i * 8; // +8 moves one rank up
			// If the new square is on rank 7 (the top edge), do not include it in the mask
			// and stop further movement in this direction.
			if ( ( new_square / 8 ) == 7 )
			{
				break;
			}
			// Add the new square to the current rook bitboard mask
			rook_masks[ s ] |= ( 1ULL << new_square );
		}

		// Going down (decreasing rank)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps down would exceed the board boundaries (rank 0)
			if ( s_rank - i < 0 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s - i * 8; // -8 moves one rank down
			// If the new square is on rank 0 (the bottom edge), do not include it.
			if ( ( new_square / 8 ) == 0 )
			{
				break;
			}
			// Add the new square to the current rook bitboard mask
			rook_masks[ s ] |= ( 1ULL << new_square );
		}

		// Going right (increasing file)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps right would exceed the board boundaries (file 7)
			if ( s_file + i > 7 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s + i; // +1 moves one file right
			// If the new square is on file 7 (the right edge), or if it wraps to a new rank
			// (meaning it went past the edge), do not include it and stop.
			if ( ( new_square % 8 ) == 7 || ( new_square / 8 ) != s_rank )
			{
				break;
			}
			// Add the new square to the current rook bitboard mask
			rook_masks[ s ] |= ( 1ULL << new_square );
		}

		// Going left (decreasing file)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps left would exceed the board boundaries (file 0)
			if ( s_file - i < 0 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s - i; // -1 moves one file left
			// If the new square is on file 0 (the left edge), or if it wraps to a new rank
			// (meaning it went past the edge), do not include it and stop.
			if ( ( new_square % 8 ) == 0 || ( new_square / 8 ) != s_rank )
			{
				break;
			}
			// Add the new square to the current rook bitboard mask
			rook_masks[ s ] |= ( 1ULL << new_square );
		}

		// Initialize the current bitboard for bishop moves for square 's'
		bishop_masks[ s ] = 0ULL;

		// --- Bishop Masking ---

		// Going up-right (increasing rank and file)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps up-right would exceed board boundaries (rank 7 or file 7)
			if ( s_rank + i > 7 || s_file + i > 7 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s + i * 9; // +8 for rank, +1 for file
			// If the new square is on rank 7 or file 7 (an edge), do not include it.
			if ( ( new_square / 8 ) == 7 || ( new_square % 8 ) == 7 )
			{
				break;
			}
			// Add the new square to the current bishop bitboard mask
			bishop_masks[ s ] |= ( 1ULL << new_square );
		}

		// Going up-left (increasing rank, decreasing file)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps up-left would exceed board boundaries (rank 7 or file 0)
			if ( s_rank + i > 7 || s_file - i < 0 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s + i * 7; // +8 for rank, -1 for file
			// If the new square is on rank 7 or file 0 (an edge), do not include it.
			if ( ( new_square / 8 ) == 7 || ( new_square % 8 ) == 0 )
			{
				break;
			}
			// Add the new square to the current bishop bitboard mask
			bishop_masks[ s ] |= ( 1ULL << new_square );
		}

		// Going down-right (decreasing rank, increasing file)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps down-right would exceed board boundaries (rank 0 or file 7)
			if ( s_rank - i < 0 || s_file + i > 7 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s - i * 7; // -8 for rank, +1 for file
			// If the new square is on rank 0 or file 7 (an edge), do not include it.
			if ( ( new_square / 8 ) == 0 || ( new_square % 8 ) == 7 )
			{
				break;
			}
			// Add the new square to the current bishop bitboard mask
			bishop_masks[ s ] |= ( 1ULL << new_square );
		}

		// Going down-left (decreasing rank and file)
		// Iterate up to 7 steps
		for ( int i = 1; i < 8; i++ )
		{
// Check if moving 'i' steps down-left would exceed board boundaries (rank 0 or file 0)
			if ( s_rank - i < 0 || s_file - i < 0 )
			{
				break; // If out of bounds, stop
			}
			// Calculate the new square index
			int new_square = s - i * 9; // -8 for rank, -1 for file
			// If the new square is on rank 0 or file 0 (an edge), do not include it.
			if ( ( new_square / 8 ) == 0 || ( new_square % 8 ) == 0 )
			{
				break;
			}
			// Add the new square to the current bishop bitboard mask
			bishop_masks[ s ] |= ( 1ULL << new_square );
		}
	}
}



/**
 * @brief Finds magic numbers and their corresponding shift values for
 * rook or bishop attack tables using a brute-force approach.
 *
 * This function iterates through potential magic numbers for each square and its
 * associated mask, attempting to find a magic number that maps all possible
 * blocker subsets to unique indices within a lookup table.
 *
 * @param masks An array of 64 bitboards, where each bitboard represents
 * the relevant squares (blocker mask) for a given piece type
 * and starting square.
 * @param piece_type A string indicating the piece type ("rook" or "bishop").
 * @param magics_out A pointer to an array of 64 bitboards to store the
 * found magic numbers. This array will be modified in place.
 * @param shifts_out A pointer to an array of 64 integers to store the
 * calculated shift values for each magic number.
 * This array will be modified in place.
 */
void find_magics( const bitboard masks[ 64 ], const char *piece_type,
				  bitboard magics_out[ 64 ], int shifts_out[ 64 ] )
{
// Initialize random number generator with current time.
	MTRand mtr = seedRand( time( NULL ) );

	int max_index_bits_for_piece_type;
	if ( strcmp( piece_type, "rook" ) == 0 )
	{
		max_index_bits_for_piece_type = 12;
	}
	else
	{ // Assuming "bishop"
		max_index_bits_for_piece_type = 9;
	}

	for ( int s = 0; s < 64; s++ )
	{
		bitboard mask = masks[ s ];

		// Using std::cout
		std::cout << "Finding " << piece_type << " magic for square " << s << "...\n";

		int set_bits[ 14 ]{};
		int num_set_bits = 0;
		for ( int i = 0; i < 64; i++ )
		{
			if ( ( mask >> i ) & 1 )
			{
				set_bits[ num_set_bits++ ] = i;
			}
		}

		const int num_subsets = 1 << num_set_bits;
		// Using std::cout
		std::cout << "    Number of set bits in mask: " << num_set_bits << "\n";
		std::cout << "    Number of subsets to check: " << num_subsets << "\n";

		int magic_shift_amount = 64 - num_set_bits;

		// Temporary hash table for collision detection for the current magic candidate.
		std::vector<bitboard> temp_indexes_table( num_subsets );

		long long tried_count = 0;
		long long tried_resets = 0;
		int max_non_collisions = -1;
		bitboard best_magic_candidate = 0ULL;

		while ( 1 )
		{
			tried_count++;

			if ( tried_count % 100 == 0 )
			{
				if ( max_non_collisions > 0 )
				{
					// Using std::cout for progress updates
					std::cout << "\r    Tried " << tried_count << " magic numbers. Best candidate so far 0x"
						<< std::hex << std::uppercase << best_magic_candidate << std::dec // Output in hex, then revert to dec
						<< " validated " << max_non_collisions << " subsets." << std::flush; // Flush for immediate output
				}
				else
				{
					// Using std::cout for progress updates
					std::cout << "\r    Tried " << tried_count << " magic numbers so far..." << std::flush; // Flush for immediate output
				}
				// fflush(stdout) is replaced by std::flush
			}

			if ( tried_count > MAX_TRIES_PER_SEED )
			{
				// Using std::cout
				std::cout << "\r    Exceeded " << MAX_TRIES_PER_SEED << " attempts. Restarting search for square " << s << "...                                   \n";
				tried_count = 0;
				tried_resets++;
				seedRand( time( NULL ) + static_cast< unsigned long long >( s ) * 1000 );
				max_non_collisions = -1;
				continue;
			}

			// Fill the vector with the sentinel value
			std::fill( temp_indexes_table.begin(), temp_indexes_table.end(), ( bitboard ) INVALID_SUBSET_SENTINEL );

			bitboard magic_candidate = get_random_sparse_ull();

			int still_valid = 1;
			int current_non_collisions = 0;

			for ( int i = 0; i < num_subsets; i++ )
			{
				bitboard subset = 0ULL;
				for ( int j = 0; j < num_set_bits; j++ )
				{
					if ( ( i >> j ) & 1 )
					{
						subset |= ( 1ULL << set_bits[ j ] );
					}
				}

				bitboard index = ( subset * magic_candidate ) >> magic_shift_amount;

				if ( index >= ( 1ULL << num_set_bits ) || index >= ( 1ULL << max_index_bits_for_piece_type ) )
				{
					still_valid = 0;
					break;
				}

				if ( temp_indexes_table[ index ] == INVALID_SUBSET_SENTINEL )
				{
					temp_indexes_table[ index ] = subset;
					current_non_collisions++;
				}
				else if ( temp_indexes_table[ index ] != subset )
				{
					still_valid = 0;
					break;
				}
			}

			if ( still_valid )
			{
				// Using std::cout
				std::cout << "\r    Found magic for square " << s << " after " << MAX_TRIES_PER_SEED * tried_resets + tried_count << " attempts!                                         \n";
				std::cout << "    Magic number: 0x" << std::hex << std::uppercase << magic_candidate << std::dec << "\n";
				std::cout << "    Shift: " << magic_shift_amount << "\n";

				magics_out[ s ] = magic_candidate;
				shifts_out[ s ] = magic_shift_amount;
				break;
			}
			else
			{
				if ( current_non_collisions > max_non_collisions )
				{
					max_non_collisions = current_non_collisions;
					best_magic_candidate = magic_candidate;
				}
			}
		}
	}
}

/**
 * @brief Generates the valid attack bitboard for a rook on a given square
 * with a specific blocker subset.
 *
 * This function is used internally to populate the attack lookup tables.
 * It simulates rook movement from 'square', stopping at the first blocker
 * encountered in each direction (including the blocker itself in the attack).
 *
 * @param square The starting square of the rook (0-63).
 * @param subset A bitboard representing the occupied squares (blockers) on the board.
 * @return A bitboard representing all squares the rook can attack given the blockers.
 */
bitboard generate_valid_moves_rook( int square, bitboard subset )
{
	int s_rank = square / 8;
	int s_file = square % 8;

	bitboard legals = 0ULL;

	// going up
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_rank + i > 7 )
		{ // Check if going past rank 7
			break;
		}

		int new_square = square + i * 8;
		legals |= ( 1ULL << new_square ); // Add the square to legal moves

		// If a blocker is encountered on this new square, stop searching in this direction
		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	// going down
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_rank - i < 0 )
		{ // Check if going past rank 0
			break;
		}

		int new_square = square - i * 8;
		legals |= ( 1ULL << new_square ); // Add the square to legal moves

		// If a blocker is encountered on this new square, stop searching in this direction
		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	// going right
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_file + i > 7 )
		{ // Check if going past file 7
			break;
		}

		int new_square = square + i;
		// Ensure we don't wrap around to the next rank if we hit the edge
		if ( ( new_square / 8 ) != s_rank )
		{
			break;
		}
		legals |= ( 1ULL << new_square ); // Add the square to legal moves

		// If a blocker is encountered on this new square, stop searching in this direction
		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	// going left
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_file - i < 0 )
		{ // Check if going past file 0
			break;
		}

		int new_square = square - i;
		// Ensure we don't wrap around to the previous rank if we hit the edge
		if ( ( new_square / 8 ) != s_rank )
		{
			break;
		}
		legals |= ( 1ULL << new_square ); // Add the square to legal moves

		// If a blocker is encountered on this new square, stop searching in this direction
		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	return legals;
}

/**
 * @brief Generates the full lookup table for rook attacks using the pre-calculated
 * masks, magic numbers, and shifts.
 *
 * This function iterates through all 64 squares and, for each square, generates
 * all possible blocker subsets (based on its mask). For each subset, it calculates
 * the actual legal moves using `generate_valid_moves_rook` and then stores
 * these moves in a global `rook_attack_tables` array at an index determined
 * by the magic number and shift.
 *
 * @param masks An array of 64 bitboards, representing the blocker masks for rooks.
 * @param magics An array of 64 bitboards, containing the magic numbers for rooks.
 * @param shifts An array of 64 integers, containing the shift values for rooks.
 * @param attack_tables_out A pointer to the global array where all attack bitboards will be stored.
 * @param attack_table_indices_out A pointer to the global array where the starting
 * indices for each square's attack sub-table will be stored.
 */
void generate_lookup_table_rook( const bitboard masks[ 64 ], const bitboard magics[ 64 ], const int shifts[ 64 ],
								 bitboard attack_tables_out[ MAX_ROOK_ATTACKS_TABLE_SIZE ],
								 int attack_table_indices_out[ 64 ] )
{
	int current_table_offset = 0; // Tracks the current position in the global attack_tables_out array

	for ( int s = 0; s < 64; s++ )
	{
		bitboard mask = masks[ s ];

		// Find all set bits in the mask (i.e., the blocker squares)
		int set_bits[ MAX_ROOK_SET_BITS ]{};
		int num_set_bits = 0;
		for ( int i = 0; i < 64; i++ )
		{
			if ( ( mask >> i ) & 1 )
			{
				if ( num_set_bits < MAX_ROOK_SET_BITS )
				{
					set_bits[ num_set_bits++ ] = i;
				}
				else
				{
					fprintf( stderr, "Warning: Rook mask for square %d has more set bits than %d.\n", s, MAX_ROOK_SET_BITS );
					break;
				}
			}
		}

		int num_subsets = 1 << num_set_bits;

		// Store the starting index for this square's attack sub-table
		attack_table_indices_out[ s ] = current_table_offset;

		// Iterate through all possible subsets of blockers for this square
		for ( int i = 0; i < num_subsets; i++ )
		{
			bitboard subset = 0ULL;
			for ( int j = 0; j < num_set_bits; j++ )
			{
				if ( ( i >> j ) & 1 )
				{
					subset |= ( 1ULL << set_bits[ j ] );
				}
			}

			// Calculate the valid moves for this subset
			bitboard valid_moves = generate_valid_moves_rook( s, subset );

			// Calculate the index into the attack table using the magic number and shift
			int table_index = ( int ) ( ( subset * magics[ s ] ) >> shifts[ s ] );

			// Store the valid moves in the global attack table at the calculated position
			// The index is offset by the square's starting index in the table.
			attack_tables_out[ current_table_offset + table_index ] = valid_moves;
		}

		// Advance the global offset for the next square's attack table
		current_table_offset += num_subsets;
	}
}


/**
 * @brief Generates the valid attack bitboard for a bishop on a given square
 * with a specific blocker subset.
 *
 * This function is used internally to populate the attack lookup tables.
 * It simulates bishop movement from 'square', stopping at the first blocker
 * encountered in each direction (including the blocker itself in the attack).
 *
 * @param square The starting square of the bishop (0-63).
 * @param subset A bitboard representing the occupied squares (blockers) on the board.
 * @return A bitboard representing all squares the bishop can attack given the blockers.
 */
bitboard generate_valid_moves_bishop( int square, bitboard subset )
{
	int s_rank = square / 8;
	int s_file = square % 8;

	bitboard legals = 0ULL;

	// going up-right
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_rank + i > 7 || s_file + i > 7 )
		{
			break;
		}

		int new_square = square + i * 9;
		legals |= ( 1ULL << new_square );

		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	// going up-left
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_rank + i > 7 || s_file - i < 0 )
		{
			break;
		}

		int new_square = square + i * 7;
		legals |= ( 1ULL << new_square );

		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	// going down-right
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_rank - i < 0 || s_file + i > 7 )
		{
			break;
		}

		int new_square = square - i * 7;
		legals |= ( 1ULL << new_square );

		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	// going down-left
	for ( int i = 1; i < 8; i++ )
	{
		if ( s_rank - i < 0 || s_file - i < 0 )
		{
			break;
		}

		int new_square = square - i * 9;
		legals |= ( 1ULL << new_square );

		if ( ( subset >> new_square ) & 1 )
		{
			break;
		}
	}

	return legals;
}

/**
 * @brief Generates the full lookup table for bishop attacks using the pre-calculated
 * masks, magic numbers, and shifts.
 *
 * This function iterates through all 64 squares and, for each square, generates
 * all possible blocker subsets (based on its mask). For each subset, it calculates
 * the actual legal moves using `generate_valid_moves_bishop` and then stores
 * these moves in a global `bishop_attack_tables` array at an index determined
 * by the magic number and shift.
 *
 * @param masks An array of 64 bitboards, representing the blocker masks for bishops.
 * @param magics An array of 64 bitboards, containing the magic numbers for bishops.
 * @param shifts An array of 64 integers, containing the shift values for bishops.
 * @param attack_tables_out A pointer to the global array where all attack bitboards will be stored.
 * @param attack_table_indices_out A pointer to the global array where the starting
 * indices for each square's attack sub-table will be stored.
 */
void generate_lookup_table_bishop( const bitboard masks[ 64 ], const bitboard magics[ 64 ], const int shifts[ 64 ],
								   bitboard attack_tables_out[ MAX_BISHOP_ATTACKS_TABLE_SIZE ],
								   int attack_table_indices_out[ 64 ] )
{
	int current_table_offset = 0; // Tracks the current position in the global attack_tables_out array

	for ( int s = 0; s < 64; s++ )
	{
		bitboard mask = masks[ s ];

		// Find all set bits in the mask (i.e., the blocker squares)
		int set_bits[ MAX_BISHOP_SET_BITS ]{};
		int num_set_bits = 0;
		for ( int i = 0; i < 64; i++ )
		{
			if ( ( mask >> i ) & 1 )
			{
				if ( num_set_bits < MAX_BISHOP_SET_BITS )
				{
					set_bits[ num_set_bits++ ] = i;
				}
				else
				{
					fprintf( stderr, "Warning: Bishop mask for square %d has more set bits than %d.\n", s, MAX_BISHOP_SET_BITS );
					break;
				}
			}
		}

		int num_subsets = 1 << num_set_bits;

		// Store the starting index for this square's attack sub-table
		attack_table_indices_out[ s ] = current_table_offset;

		// Iterate through all possible subsets of blockers for this square
		for ( int i = 0; i < num_subsets; i++ )
		{
			bitboard subset = 0ULL;
			for ( int j = 0; j < num_set_bits; j++ )
			{
				if ( ( i >> j ) & 1 )
				{
					subset |= ( 1ULL << set_bits[ j ] );
				}
			}

			// Calculate the valid moves for this subset
			bitboard valid_moves = generate_valid_moves_bishop( s, subset );

			// Calculate the index into the attack table using the magic number and shift
			int table_index = ( int ) ( ( subset * magics[ s ] ) >> shifts[ s ] );

			// Store the valid moves in the global attack table at the calculated position
			// The index is offset by the square's starting index in the table.
			attack_tables_out[ current_table_offset + table_index ] = valid_moves;
		}

		// Advance the global offset for the next square's attack table
		current_table_offset += num_subsets;
	}
}


// Define a reasonable maximum path length for buffers
#define MAX_PATH_LENGTH 1024

/**
 * @brief Writes the precomputed chess data (masks, magic numbers, shifts, and lookup tables)
 * to C++ header files (Types.hpp, RookMoves.hpp, BishopMoves.hpp) in the same directory
 * as the calling .cpp file.
 *
 * This function serializes the generated bitboard data into C++ `constexpr std::array`
 * declarations, allowing them to be included and used as compile-time constants
 * in a C++ chess engine.
 *
 * @param rook_masks Array of 64 rook blocker masks.
 * @param rook_magics Array of 64 rook magic numbers.
 * @param rook_shifts Array of 64 rook shift values.
 * @param bishop_masks Array of 64 bishop blocker masks.
 * @param bishop_magics Array of 64 bishop magic numbers.
 * @param bishop_shifts Array of 64 bishop shift values.
 */
void write_cpp_headers_to_file( const bitboard rook_masks[ 64 ], const bitboard rook_magics[ 64 ], const int rook_shifts[ 64 ],
								const bitboard bishop_masks[ 64 ], const bitboard bishop_magics[ 64 ], const int bishop_shifts[ 64 ] )
{
	FILE *fp;
	int i, j;

	// --- Determine the directory of the current source file ---
	char current_file_path_buffer[ MAX_PATH_LENGTH ];
	char base_dir[ MAX_PATH_LENGTH ];
	char *last_slash = NULL;

	// Copy __FILE__ to a mutable buffer as __FILE__ is a string literal and shouldn't be modified.
	// Using strncpy to prevent buffer overflow.
	strncpy( current_file_path_buffer, __FILE__, sizeof( current_file_path_buffer ) - 1 );
	current_file_path_buffer[ sizeof( current_file_path_buffer ) - 1 ] = '\0'; // Ensure null-termination

	// Find the last path separator, checking for both Unix-like '/' and Windows-like '\'
	last_slash = strrchr( current_file_path_buffer, '/' );
	if ( !last_slash )
	{
		last_slash = strrchr( current_file_path_buffer, '\\' );
	}

	if ( last_slash )
	{
		// If a slash was found, null-terminate the string at that point
		// to isolate the directory part. Add 1 to last_slash to keep the slash
		// if we want to build an absolute path and guarantee a trailing slash.
		// For snprintf with %s/filename, it's fine to null-terminate before the slash.
		*last_slash = '\0';
		strncpy( base_dir, current_file_path_buffer, sizeof( base_dir ) - 1 );
		base_dir[ sizeof( base_dir ) - 1 ] = '\0';
	}
	else
	{
		// If no slash found, assume the current working directory of the compiler/build system
		// is also the source file's directory (e.g., when compiling from the same directory).
		strcpy( base_dir, "." );
	}

	// Buffers for the full paths of the output files
	char rook_file_path[ MAX_PATH_LENGTH ];
	char bishop_file_path[ MAX_PATH_LENGTH ];

	// Construct the full paths for the output files using the determined base directory.
	// Using snprintf for safe string concatenation.
	snprintf( rook_file_path, sizeof( rook_file_path ), "%s/RookMoves.hpp", base_dir );
	snprintf( bishop_file_path, sizeof( bishop_file_path ), "%s/BishopMoves.hpp", base_dir );


	// --- Write RookMoves.hpp ---
	// Open the file using the constructed full path
	fp = fopen( rook_file_path, "w" );
	if ( fp == NULL )
	{
		perror( "Error opening RookMoves.hpp" );
		fprintf( stderr, "Failed to open file: %s\n", rook_file_path ); // Provide the exact path that failed
		return;
	}
	fprintf( fp, "// Generated C++ Rook Move Lookup Table\n" );
	fprintf( fp, "// This file is automatically generated by a C program.\n" );
	fprintf( fp, "// Do not modify manually.\n" );
	fprintf( fp, "#pragma once\n\n" );
	fprintf( fp, "#include \"Types.hpp\"\n" );
	fprintf( fp, "#include <array>\n" );
	fprintf( fp, "#include <cstddef> // Required for size_t\n\n" );
	fprintf( fp, "namespace chessSDL3\n{\n" );
	fprintf( fp, "\tnamespace precomputed\n{\n" );
	fprintf( fp, "\t\tnamespace RookMoves\n{\n" );

	// Rook Masks
	fprintf( fp, "\t\t\tconstexpr std::array<types::bitboard, 64> ROOK_MASKS = {\n\t\t\t\t" );
	for ( i = 0; i < 64; i++ )
	{
		fprintf( fp, "0x%llXULL", rook_masks[ i ] );
		if ( i < 63 )
		{
			fprintf( fp, ", " );
		}
		if ( ( i + 1 ) % 8 == 0 && i < 63 )
		{
			fprintf( fp, "\n\t\t\t\t" );
		}
	}
	fprintf( fp, "\n\t\t\t};\n\n" );

	// Rook Magic Numbers
	fprintf( fp, "\t\t\tconstexpr std::array<types::bitboard, 64> ROOK_MAGIC_NUMBERS = {\n\t\t\t\t" );
	for ( i = 0; i < 64; i++ )
	{
		fprintf( fp, "0x%llXULL", rook_magics[ i ] );
		if ( i < 63 )
		{
			fprintf( fp, ", " );
		}
		if ( ( i + 1 ) % 8 == 0 && i < 63 )
		{
			fprintf( fp, "\n\t\t\t\t" );
		}
	}
	fprintf( fp, "\n\t\t\t};\n\n" );

	// Rook Shifts
	fprintf( fp, "\t\t\tconstexpr std::array<size_t, 64> ROOK_SHIFTS = {\n\t\t\t\t" );
	for ( i = 0; i < 64; i++ )
	{
		fprintf( fp, "%d", rook_shifts[ i ] );
		if ( i < 63 )
		{
			fprintf( fp, ", " );
		}
		if ( ( i + 1 ) % 16 == 0 && i < 63 )
		{ // More compact line for shifts
			fprintf( fp, "\n\t\t\t\t" );
		}
	}
	fprintf( fp, "\n\t\t\t};\n\n" );

	// Rook Moves Table
	fprintf( fp, "\t\t\t// The maximum possible size for a single square's attack table for rooks (2^MAX_ROOK_SET_BITS).\n" );
	fprintf( fp, "\t\t\tconstexpr size_t MAX_ROOK_TABLE_SIZE_PER_SQUARE = (1 << %d);\n\n", MAX_ROOK_SET_BITS );
	fprintf( fp, "\t\t\tconstexpr std::array<std::array<types::bitboard, MAX_ROOK_TABLE_SIZE_PER_SQUARE>, 64> ROOK_MOVES_TABLE = {\n" );
	for ( i = 0; i < 64; i++ )
	{ // For each square
		bitboard mask = rook_masks[ i ];
		int num_set_bits = 0;
		for ( int k = 0; k < 64; k++ )
		{
			if ( ( mask >> k ) & 1 )
			{
				num_set_bits++;
			}
		}
		int num_subsets = 1 << num_set_bits;

		fprintf( fp, "\t\t\t\t// Square %d\n", i );
		fprintf( fp, "\t\t\t\tstd::array<types::bitboard, MAX_ROOK_TABLE_SIZE_PER_SQUARE>{\n" );
		fprintf( fp, "\t\t\t\t\t" );
		int start_index = rook_attack_table_start_indices[ i ];
		for ( j = 0; j < ( 1 << MAX_ROOK_SET_BITS ); j++ )
		{ // Loop up to max possible index size
			if ( j < num_subsets )
			{
				// Use the actual generated attack for this magic index
				fprintf( fp, "0x%llXULL", rook_attack_tables[ start_index + j ] );
			}
			else
			{
				// Fill remaining with 0ULL
				fprintf( fp, "0ULL" );
			}
			if ( j < ( 1 << MAX_ROOK_SET_BITS ) - 1 )
			{
				fprintf( fp, ", " );
			}
			if ( ( j + 1 ) % 8 == 0 && j < ( 1 << MAX_ROOK_SET_BITS ) - 1 )
			{
				fprintf( fp, "\n\t\t\t\t\t" );
			}
		}
		fprintf( fp, "\n\t\t\t\t}%s\n", ( i < 63 ) ? "," : "" );
	}
	fprintf( fp, "\t\t\t};\n\n" );

	fprintf( fp, "\t\t} // namespace RookMoves\n" );
	fprintf( fp, "\t} // namespace precomputed\n" );
	fprintf( fp, "} // namespace chessSDL3\n" );
	fclose( fp );
	printf( "Generated %s\n", rook_file_path ); // Report the full path


	// --- Write BishopMoves.hpp ---
	// Open the file using the constructed full path
	fp = fopen( bishop_file_path, "w" );
	if ( fp == NULL )
	{
		perror( "Error opening BishopMoves.hpp" );
		fprintf( stderr, "Failed to open file: %s\n", bishop_file_path ); // Provide the exact path that failed
		return;
	}
	fprintf( fp, "// Generated C++ Bishop Move Lookup Table\n" );
	fprintf( fp, "// This file is automatically generated by a C program.\n" );
	fprintf( fp, "// Do not modify manually.\n" );
	fprintf( fp, "#pragma once\n\n" );
	fprintf( fp, "#include \"Types.hpp\"\n" );
	fprintf( fp, "#include <array>\n" );
	fprintf( fp, "#include <cstddef> // Required for size_t\n\n" );
	fprintf( fp, "namespace chessSDL3\n{\n" );
	fprintf( fp, "\tnamespace precomputed\n{\n" );
	fprintf( fp, "\t\tnamespace BishopMoves\n{\n" );

	// Bishop Masks
	fprintf( fp, "\t\t\tconstexpr std::array<types::bitboard, 64> BISHOP_MASKS = {\n\t\t\t\t" );
	for ( i = 0; i < 64; i++ )
	{
		fprintf( fp, "0x%llXULL", bishop_masks[ i ] );
		if ( i < 63 )
		{
			fprintf( fp, ", " );
		}
		if ( ( i + 1 ) % 8 == 0 && i < 63 )
		{
			fprintf( fp, "\n\t\t\t\t" ); // Corrected indentation for consistency
		}
	}
	fprintf( fp, "\n\t\t\t};\n\n" );

	// Bishop Magic Numbers
	fprintf( fp, "\t\t\tconstexpr std::array<types::bitboard, 64> BISHOP_MAGIC_NUMBERS = {\n\t\t\t\t" );
	for ( i = 0; i < 64; i++ )
	{
		fprintf( fp, "0x%llXULL", bishop_magics[ i ] );
		if ( i < 63 )
		{
			fprintf( fp, ", " );
		}
		if ( ( i + 1 ) % 8 == 0 && i < 63 )
		{
			fprintf( fp, "\n\t\t\t\t" );
		}
	}
	fprintf( fp, "\n\t\t\t};\n\n" );

	// Bishop Shifts
	fprintf( fp, "\t\t\tconstexpr std::array<size_t, 64> BISHOP_SHIFTS = {\n\t\t\t\t" );
	for ( i = 0; i < 64; i++ )
	{
		fprintf( fp, "%d", bishop_shifts[ i ] );
		if ( i < 63 )
		{
			fprintf( fp, ", " );
		}
		if ( ( i + 1 ) % 16 == 0 && i < 63 )
		{
			fprintf( fp, "\n\t\t\t\t" );
		}
	}
	fprintf( fp, "\n\t\t\t};\n\n" );

	// Bishop Moves Table
	fprintf( fp, "\t\t\t// The maximum possible size for a single square's attack table for bishops (2^MAX_BISHOP_SET_BITS).\n" );
	fprintf( fp, "\t\t\tconstexpr size_t MAX_BISHOP_TABLE_SIZE_PER_SQUARE = (1 << %d); \n\n", MAX_BISHOP_SET_BITS ); // Corrected spacing
	fprintf( fp, "\t\t\tconstexpr std::array<std::array<types::bitboard, MAX_BISHOP_TABLE_SIZE_PER_SQUARE>, 64> BISHOP_MOVES_TABLE = {\n" );
	for ( i = 0; i < 64; i++ )
	{ // For each square
		bitboard mask = bishop_masks[ i ];
		int num_set_bits = 0;
		for ( int k = 0; k < 64; k++ )
		{
			if ( ( mask >> k ) & 1 )
			{
				num_set_bits++;
			}
		}
		int num_subsets = 1 << num_set_bits;

		fprintf( fp, "\t\t\t\t// Square %d\n", i );
		fprintf( fp, "\t\t\t\tstd::array<types::bitboard, MAX_BISHOP_TABLE_SIZE_PER_SQUARE>{\n" );
		fprintf( fp, "\t\t\t\t\t" );
		int start_index = bishop_attack_table_start_indices[ i ];
		for ( j = 0; j < ( 1 << MAX_BISHOP_SET_BITS ); j++ )
		{ // Loop up to max possible index size
			if ( j < num_subsets )
			{
				// Use the actual generated attack for this magic index
				fprintf( fp, "0x%llXULL", bishop_attack_tables[ start_index + j ] );
			}
			else
			{
				// Fill remaining with 0ULL
				fprintf( fp, "0ULL" );
			}
			if ( j < ( 1 << MAX_BISHOP_SET_BITS ) - 1 )
			{
				fprintf( fp, ", " );
			}
			if ( ( j + 1 ) % 8 == 0 && j < ( 1 << MAX_BISHOP_SET_BITS ) - 1 )
			{
				fprintf( fp, "\n\t\t\t\t\t" );
			}
		}
		fprintf( fp, "\n\t\t\t\t}%s\n", ( i < 63 ) ? "," : "" );
	}
	fprintf( fp, "\t\t\t};\n\n" );

	fprintf( fp, "\t\t} // namespace BishopMoves\n" );
	fprintf( fp, "\t} // namespace precomputed\n" );
	fprintf( fp, "} // namespace chessSDL3\n" );
	fclose( fp );
	printf( "Generated %s\n", bishop_file_path ); // Report the full path
}

// Example Usage (optional, for testing)
void print_bitboard( bitboard bb )
{
	for ( int rank = 7; rank >= 0; rank-- )
	{
		for ( int file = 0; file < 8; file++ )
		{
			int square = rank * 8 + file;
			if ( ( bb >> square ) & 1 )
			{
				printf( "1 " );
			}
			else
			{
				printf( "0 " );
			}
		}
		printf( "\n" );
	}
	printf( "\n" );
}

int main()
{
	bitboard rook_masks[ 64 ];
	bitboard bishop_masks[ 64 ];
	bitboard rook_magics[ 64 ];
	int rook_shifts[ 64 ];
	bitboard bishop_magics[ 64 ];
	int bishop_shifts[ 64 ];

	mtrand = seedRand( time( NULL ) );

	printf( "Starting...\n" );

	// 1. Generate Masks
	generate_masks( rook_masks, bishop_masks );
	printf( "Finished Generating Masks\n" );

	// 2. Find Magic Numbers
	printf( "--- Finding Rook Magics ---\n" );
	find_magics( rook_masks, "rook", rook_magics, rook_shifts );
	printf( "Finished Finding Rook Magics\n" );

	printf( "\n--- Finding Bishop Magics ---\n" );
	find_magics( bishop_masks, "bishop", bishop_magics, bishop_shifts );
	printf( "Finished Finding Bishop Magics\n" );

	// 3. Generate Lookup Tables
	printf( "\n--- Generating Rook Lookup Table ---\n" );
	generate_lookup_table_rook( rook_masks, rook_magics, rook_shifts,
								rook_attack_tables, rook_attack_table_start_indices );
	printf( "Finished Generating Rook Lookup Table\n" );

	printf( "\n--- Generating Bishop Lookup Table ---\n" );
	generate_lookup_table_bishop( bishop_masks, bishop_magics, bishop_shifts,
								  bishop_attack_tables, bishop_attack_table_start_indices );
	printf( "Finished Generating Bishop Lookup Table\n" );

	// 4. Write C++ Headers
	printf( "\n--- Writing C++ Header Files ---\n" );
	write_cpp_headers_to_file( rook_masks, rook_magics, rook_shifts,
							   bishop_masks, bishop_magics, bishop_shifts );

	printf( "\nGeneration Complete! Replace the old headers with the new 'RookMoves.hpp' and 'BishopMoves.hpp' files in build dir.\n" );

	return 0;
}