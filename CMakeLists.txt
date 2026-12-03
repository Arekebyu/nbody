cmake_minimum_required(VERSION 3.15)
project(MultiFileProject VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Crucial for Neovim/clangd: Generates compile_commands.json
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Include the headers directory
include_directories(include)

find_package(OpenMP REQUIRED)

# Gather all source files
file(GLOB_RECURSE SOURCES "src/*.cpp")


# Define the final executable
add_executable(nbody ${SOURCES})

target_link_libraries(nbody PRIVATE OpenMP::OpenMP_CXX)

# architecture-specific stuff
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    target_compile_options(nbody PRIVATE -mbmi2)
elseif(CMAKE_SYSTEM_PROCESSOR MATCHES "aarch64|ARM64")
    target_compile_options(nbody PRIVATE)
endif()
