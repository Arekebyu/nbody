BUILD_DIR := build
CMAKE_FLAGS := -DCMAKE_BUILD_TYPE=Release

.PHONY: all benchmark render vis clean test

# Default: configure and build headless + ffmpeg renderer
all:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS)
	cmake --build $(BUILD_DIR) -j

benchmark:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS)
	cmake --build $(BUILD_DIR) --target nbody_benchmark -j

render:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS) -DBUILD_FFMPEG_RENDERER=ON
	cmake --build $(BUILD_DIR) --target nbody_render -j
	./build/nbody_render

vis:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS) -DBUILD_RAYLIB_VIS=ON
	cmake --build $(BUILD_DIR) --target nbody_vis -j

clean:
	rm -rf $(BUILD_DIR)

test:
	cmake -B $(BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug 
	cmake --build $(BUILD_DIR) --target nbody_benchmark -j

bench: benchmark
	perf stat ./build/nbody_benchmark
