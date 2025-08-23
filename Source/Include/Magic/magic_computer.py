import random
from typing import Tuple,List,Dict

# Define bitboard constants and functions
# (e.g., bit manipulation, generating masks, etc.)

bitboard = int
def generate_masks() -> Tuple[List[bitboard], List[bitboard]]:
    rook_masks: List[bitboard] = []
    bishop_masks: List[bitboard] = []

    for s in range(64):
        s_rank = s // 8
        s_file = s % 8

        rook_current_bitboard: bitboard = 0;

        # rook masking start

        # going up
        for i in range(1, 8):
            if (s_rank == 7):
                break

            new_square = s + i*8
            new_s_rank = new_square//8
            if (new_s_rank == 7):
                break

            rook_current_bitboard |= 1 << new_square

        # going down
        for i in range(1, 8):
            if (s_rank == 0):
                break

            new_square = s - i*8
            new_s_rank = new_square//8
            if (new_s_rank == 0):
                break

            rook_current_bitboard |= 1 << new_square

        # going right
        for i in range(1, 8):
            if (s_file == 7):
                break

            new_square = s + i
            new_s_file = new_square % 8
            new_s_rank = new_square//8
            if (new_s_file == 7 or new_s_rank != s_rank):
                break

            rook_current_bitboard |= 1 << new_square

        # going left
        for i in range(1, 8):
            if (s_file == 0):
                break

            new_square = s - i
            new_s_file = new_square % 8
            new_s_rank = new_square//8
            if (new_s_file == 0 or new_s_rank != s_rank):
                break

            rook_current_bitboard |= 1 << new_square
        
        rook_masks.append(rook_current_bitboard)

        # rook masking end

        # bishop masking begin

        bishop_current_bitboard: bitboard = 0;

        # going up-right
        for i in range(1, 8):
            if (s_file == 7 or s_rank == 7):
                break

            new_square = s + i*9
            new_s_file = new_square % 8
            new_s_rank = new_square//8

            if (new_s_file == 7 or new_s_rank == 7):
                break

            bishop_current_bitboard |= 1 << new_square

        # going up-left
        for i in range(1, 8):
            if (s_file == 0 or s_rank == 7):
                break

            new_square = s + i*7
            new_s_file = new_square % 8
            new_s_rank = new_square//8

            if (new_s_file == 0 or new_s_rank == 7):
                break

            bishop_current_bitboard |= 1 << new_square

        # going down-right
        for i in range(1, 8):
            if (s_file == 7 or s_rank == 0):
                break

            new_square = s - i*7
            new_s_file = new_square % 8
            new_s_rank = new_square//8

            if (new_s_file == 7 or new_s_rank == 0):
                break

            bishop_current_bitboard |= 1 << new_square

        # going down-left
        for i in range(1, 8):
            if (s_file == 0 or s_rank == 0):
                break

            new_square = s - i*9
            new_s_file = new_square % 8
            new_s_rank = new_square//8

            if (new_s_file == 0 or new_s_rank == 0):
                break

            bishop_current_bitboard |= 1 << new_square

        bishop_masks.append(bishop_current_bitboard)

        # bishop masking end

    return rook_masks, bishop_masks

def find_magics(masks: List[bitboard]) -> Tuple[List[int], List[int], List[List[bitboard]]]:
    magics: List[int] = []
    shifts: List[int] = []
    all_subsets: List[List[bitboard]] = []

    for mask in masks:
        set_bits: List[int] = []
        for i in range(64):
            if (mask >> i) & 1:
                set_bits.append(i)
        
        num_subsets: int = 1 << len(set_bits)

        subsets: List[bitboard] = []
        for i in range(num_subsets):
            subset: bitboard = 0
            for j in range(len(set_bits)):
                if (i >> j) & 1:
                    subset |= 1 << set_bits[j]
            subsets.append(subset)
        all_subsets.append(subsets)
            
        shift: int = 64 - len(set_bits)
        # This function implements the brute-force search
        while True:
            tried: List[int] = []
            indexes: Dict[int, bitboard] = {}
           
            still_valid: bool = True
            magic_candidate = random.getrandbits(64)
            # avoid checking the same magic twice
            # should be rare but still saves potential time
            if magic_candidate in tried: 
                continue

            for subset in subsets:
                index = (subset*magic_candidate) >> shift

                #index doesn't exist, no collision, magic still valid
                if index not in indexes:
                    indexes[index] = subset
                #index does exist, different subset? collision, magic invalid
                elif indexes[index] != subset:
                    still_valid = False
                    tried.append(magic_candidate)
                    break
                else:
                    print("Duplicate subset found")
            
            # if after loop we've found a valid magic
            if still_valid:
                magics.append(magic_candidate)
                shifts.append(shift)
                break
        
    return magics, shifts, all_subsets

def generate_valid_moves_rook(square: int, subset:bitboard) -> bitboard:
    s_rank = square // 8
    s_file = square % 8

    legals: bitboard = 0

    # going up
    for i in range(1, 8):
        if (s_rank == 7):
            break

        new_square = square + i*8
        new_s_rank = new_square//8
        if (new_s_rank == 7 or (subset >> new_square) & 1):
            legals |= 1 << new_square
            break

        legals |= 1 << new_square

    # going down
    for i in range(1, 8):
        if (s_rank == 0):
            break

        new_square = square - i*8
        new_s_rank = new_square//8
        if (new_s_rank == 0 or (subset >> new_square) & 1):
            legals |= 1 << new_square
            break

        legals |= 1 << new_square

    # going right
    for i in range(1, 8):
        if (s_file == 7):
            break

        new_square = square + i
        new_s_file = new_square % 8
        new_s_rank = new_square//8
        if (new_s_rank != s_rank ):
            break
        if (new_s_file == 7 or (subset >> new_square) & 1):
            legals |= 1 << new_square
            break
        
        legals |= 1 << new_square

    # going Left
    for i in range(1, 8):
        if (s_file == 0):
            break

        new_square = square - i
        new_s_file = new_square % 8
        new_s_rank = new_square//8
        if (new_s_rank != s_rank ):
            break
        if (new_s_file == 7 or (subset >> new_square) & 1):
            legals |= 1 << new_square
            break
        
        legals |= 1 << new_square

    return legals

def generate_lookup_table_rook(all_subsets: List[List[bitboard]], magics: List[int], shifts: List[int]) -> List[Dict[bitboard, bitboard]]:
    lookup_table: List[Dict[bitboard, bitboard]] = []

    square = 0
    for square_subsets in all_subsets:
        lookup_table.append({})
        for subset in square_subsets:
            valid_moves: bitboard = generate_valid_moves_rook(square, subset)
            lookup_table[square][(subset * magics[square]) >> shifts[square]] = valid_moves

        square+=1

    return lookup_table

def write_to_hpp_file(magic_numbers, shifts, lookup_tables, filename="magic_data.hpp"):
    with open(filename, "w") as f:
        f.write("#pragma once\n\n")
        f.write("#include \"Types.hpp\"\n")
        f.write("#include <array>\n\n")
        f.write("namespace precomputed\n{\n")
        
        # Write the magic numbers for rooks
        f.write("    constexpr std::array<types::bitboard, 64> ROOK_MAGIC_NUMBERS = {\n")
        f.write("        " + ", ".join(hex(n) for n in magic_numbers['rook']) + "\n")
        f.write("    };\n\n")

        # Write the shifts for rooks
        f.write("    constexpr std::array<size_t, 64> ROOK_SHIFTS = {\n")
        f.write("        " + ", ".join(str(s) for s in shifts['rook']) + "\n")
        f.write("    };\n\n")

        # Write the rook lookup table
        f.write("    constexpr std::array<types::bitboard, " + str(len(lookup_tables['rook'])) + "> ROOK_MOVES_TABLE = {\n")
        f.write("        " + ", ".join(hex(m) for m in lookup_tables['rook']) + "\n")
        f.write("    };\n\n")
        
        # Repeat for bishops
        
        f.write("}\n")

def main():
    rook_masks, bishop_masks = generate_masks()

    rook_magics, rook_shifts, rook_subsets = find_magics(rook_masks)
    bishop_magics, bishop_shifts, bishop_subsets = find_magics(bishop_masks)

    rook_moves_table = generate_lookup_table_rook(rook_subsets, rook_magics, rook_shifts)
    
    # all_magics = {'rook': rook_magics, 'bishop': bishop_magics}
    # all_shifts = {'rook': rook_shifts, 'bishop': bishop_shifts}
    # all_tables = {'rook': rook_moves_table, 'bishop': bishop_moves_table}
    
    # write_to_hpp_file(all_magics, all_shifts, all_tables)

if __name__ == "__main__":
    main()