# Vendored/STB/CMakeLists.txt

# Create a new library target for STB.
# Use a simple, valid name like 'stb'.
add_library(stb INTERFACE)

# Define the include directory for this library.
target_include_directories(stb INTERFACE
  $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/..>
)

# Optional: Create an alias with a namespace for cleaner downstream usage.
add_library(stb::stb ALIAS stb)