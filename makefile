.PHONY: build run

build: 
	cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
	cmake --build build

run: build
	./build/nbody
stat: build
	perf stat ./build/nbody
