.PHONY: build run

build: 
	cmake -S . -B build
	cmake --build build

run: build
	./build/nbody
stat: build
	perf stat ./build/nbody
