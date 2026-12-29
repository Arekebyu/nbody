BUILD_DIR := build
CMAKE_FLAGS := -DCMAKE_BUILD_TYPE=Release

.PHONY: all benchmark render vis clean debug test graph bench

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
	./build/nbody_vis

clean:
	rm -rf $(BUILD_DIR)

debug:
	cmake -B $(BUILD_DIR) \
		-DCMAKE_BUILD_TYPE=RelWithDebInfo \
		-DCMAKE_CXX_FLAGS_RELWITHDEBINFO="-O3 -g -DNDEBUG -fno-omit-frame-pointer"
	cmake --build $(BUILD_DIR) --target nbody_benchmark -j

test:
	cmake -B $(BUILD_DIR) $(CMAKE_FLAGS) -DBUILD_TESTS=ON
	cmake --build $(BUILD_DIR) --target nbody_test -j
	./$(BUILD_DIR)/nbody_test

graph: debug
	perf record -e cpu-clock -F 999 -g -- ./build/nbody_benchmark
	perf script --inline > ./stats/out.perf
	./FlameGraph/stackcollapse-perf.pl ./stats/out.perf | \
		./FlameGraph/flamegraph.pl --title "With Inlines" > ./stats/flamegraph.svg


bench: benchmark
	perf stat -e task-clock,context-switches,cpu-migrations,page-faults,cycles,instructions,branches,branch-misses,cache-misses,L1-dcache-loads,L1-dcache-load-misses\
		./build/nbody_benchmark
