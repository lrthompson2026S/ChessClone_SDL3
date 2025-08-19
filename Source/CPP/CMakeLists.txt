# Source/CPP/CMakeLists.txt
# This CMakeLists.txt is included by the parent CMakeLists.txt

# Define a variable to hold the list of source files in this directory
# Relative paths here are relative to Source/CPP/
set(CPP_SOURCES "Chess.cpp" "Board.cpp" "SDL3Error.cpp" "FenError.cpp" "STBIError.cpp" "Sprite.cpp" "Spritesheet.cpp")

# Add these sources to the parent target (chessSDL3)
# The parent target must be defined in a higher-level CMakeLists.txt
# before this subdirectory is added via add_subdirectory().
# PRIVATE means these sources are only for chessSDL3 itself, not its dependents.
target_sources(chessSDL3 PRIVATE ${CPP_SOURCES})