# CMakeList.txt : CMake project for chessSDL3, include source and define
# project specific logic here.
#
cmake_minimum_required(VERSION 3.16)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project(chessSDL3)

# This is your top-level source directory, NOT the 'Source' subdirectory.
# CMAKE_SOURCE_DIR is already the root of your project (chessclone/).
# We will use this to set our binary directory.

# --- Build Output Directory Configuration ---
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")

if (MSVC)
    set(CMAKE_PDB_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/$<CONFIGURATION>")
endif()
# --- End Build Output Directory Configuration ---

# This assumes the SDL source is available in vendored/SDL
add_subdirectory("Vendored/SDL3" EXCLUDE_FROM_ALL)

# Define the executable target first.
# Only add main.cpp directly here.
add_executable(chessSDL3 "Source/main.cpp")
add_executable(chessSDL3FenTests "Source/FenTests.cpp")

# Now include the Source/CPP subdirectory. This will execute Source/CPP/CMakeLists.txt,
# which then adds its sources to chessSDL3.
add_subdirectory("Source/CPP")

# Include headers for ChessClone
# Paths are relative to the CMAKE_SOURCE_DIR (chessclone/), or you can keep using
# CMAKE_CURRENT_SOURCE_DIR if you set it earlier for overall source path.
# Since main.cpp is in Source/, we need to tell it where its headers are.
target_include_directories(chessSDL3 PRIVATE "${CMAKE_SOURCE_DIR}/Source/Include")
target_include_directories(chessSDL3FenTests PRIVATE "${CMAKE_SOURCE_DIR}/Source/Include")

# Link to the actual SDL3 library.
target_link_libraries(chessSDL3 PRIVATE SDL3::SDL3)
target_link_libraries(chessSDL3FenTests PRIVATE SDL3::SDL3)

set_property(TARGET chessSDL3 PROPERTY CXX_STANDARD 23)
set_property(TARGET chessSDL3FenTests PROPERTY CXX_STANDARD 23)

# TODO: Add tests and install targets if needed