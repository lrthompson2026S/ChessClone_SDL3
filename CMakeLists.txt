# CMakeList.txt : CMake project for ChessClone_SDL3, include source and define
# project specific logic here.
#
cmake_minimum_required(VERSION 3.16)

# Enable Hot Reload for MSVC compilers if supported.
if (POLICY CMP0141)
  cmake_policy(SET CMP0141 NEW)
  set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "$<IF:$<AND:$<C_COMPILER_ID:MSVC>,$<CXX_COMPILER_ID:MSVC>>,$<$<CONFIG:Debug,RelWithDebInfo>:EditAndContinue>,$<$<CONFIG:Debug,RelWithDebInfo>:ProgramDatabase>>")
endif()

project ("ChessClone_SDL3")

# This is your top-level source directory, NOT the 'Source' subdirectory.
# CMAKE_SOURCE_DIR is already the root of your project (chessclone/).
# We will use this to set our binary directory.

# --- Build Output Directory Configuration ---
set(CMAKE_BINARY_DIR "${CMAKE_SOURCE_DIR}/Build")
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
add_executable(ChessClone_SDL3 "Source/main.cpp")

# Now include the Source/CPP subdirectory. This will execute Source/CPP/CMakeLists.txt,
# which then adds its sources to ChessClone_SDL3.
add_subdirectory("Source/CPP")

# Include headers for ChessClone
# Paths are relative to the CMAKE_SOURCE_DIR (chessclone/), or you can keep using
# CMAKE_CURRENT_SOURCE_DIR if you set it earlier for overall source path.
# Since main.cpp is in Source/, we need to tell it where its headers are.
target_include_directories(ChessClone_SDL3 PRIVATE "${CMAKE_SOURCE_DIR}/Source/Include")

# Link to the actual SDL3 library.
target_link_libraries(ChessClone_SDL3 PRIVATE SDL3::SDL3)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET ChessClone_SDL3 PROPERTY CXX_STANDARD 23)
endif()

# TODO: Add tests and install targets if needed