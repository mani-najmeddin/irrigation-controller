CXX ?= g++
CXXFLAGS = -std=c++11 -Wall -Wextra -Werror

all: test sim

build:
	mkdir -p build

build/test_irrigation: test/test_irrigation.cpp irrigation_firmware/irrigation_logic.h | build
	$(CXX) $(CXXFLAGS) -o $@ test/test_irrigation.cpp

build/simulate: sim/simulate_irrigation.cpp irrigation_firmware/irrigation_logic.h | build
	$(CXX) $(CXXFLAGS) -o $@ sim/simulate_irrigation.cpp

test: build/test_irrigation
	./build/test_irrigation

sim: build/simulate
	./build/simulate > results/irrigation_simulation.csv
	python3 sim/plot_irrigation.py results/irrigation_simulation.csv results/irrigation_simulation.png

clean:
	rm -rf build

.PHONY: all test sim clean
