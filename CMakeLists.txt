cmake_minimum_required(VERSION 3.15)
project(nbody VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

find_package(OpenMP REQUIRED)

add_library(octree_core STATIC
  src/octree.cpp
)

# Include the headers directory
target_include_directories(octree_core PUBLIC include)
target_link_libraries(octree_core PUBLIC OpenMP::OpenMP_CXX)

# architecture-specific stuff
if(CMAKE_SYSTEM_PROCESSOR MATCHES "x86_64|AMD64")
    target_compile_options(octree_core PUBLIC -mbmi2)
endif()

# fast math flag
target_compile_options(octree_core PRIVATE
    # $<$<CXX_COMPILER_ID:MSVC>:/fp:fast>
    # $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-ffast-math>
  -ffinite-math-only
  -funsafe-math-optimizations
  -freciprocal-math
  -fno-signed-zeros
  -fno-math-errno 
  -fno-trapping-math
)

add_executable(nbody_benchmark src/main.cpp)
target_link_libraries(nbody_benchmark PRIVATE octree_core)

option(BUILD_FFMPEG_RENDERER "Build the ffmpeg rawvideo pipe renderer" OFF)
if(BUILD_FFMPEG_RENDERER)
    add_executable(nbody_render src/render_ffmpeg.cpp)
    target_link_libraries(nbody_render PRIVATE octree_core)
endif()

option(BUILD_RAYLIB_VIS "Build the Raylib interactive visualizer" OFF)
if(BUILD_RAYLIB_VIS)
    find_package(raylib REQUIRED)
    add_executable(nbody_vis src/vis_raylib.cpp)
    target_link_libraries(nbody_vis PRIVATE octree_core raylib)
endif()

option(BUILD_TESTS "Build naive vs Barnes-Hut comparison tests" OFF)
if(BUILD_TESTS)
    add_library(state_naive STATIC src/state.cpp)
    target_include_directories(state_naive PUBLIC include)
    target_link_libraries(state_naive PUBLIC OpenMP::OpenMP_CXX)

    add_executable(nbody_test tests/test_energy.cpp tests/naive_runner.cpp)
    target_link_libraries(nbody_test PRIVATE octree_core state_naive)
endif()
