CXX      := g++
CXXFLAGS := -std=c++17 -O2 -Wall -Wextra -Iinclude

.PHONY: all test clean

all: bin/sicxe_asm

bin/sicxe_asm: src/main.cpp src/assembler.cpp src/optable.cpp include/assembler.hpp include/optable.hpp
	mkdir -p bin
	$(CXX) $(CXXFLAGS) src/main.cpp src/assembler.cpp src/optable.cpp -o bin/sicxe_asm

test: bin/test_assembler
	./bin/test_assembler

bin/test_assembler: tests/test_assembler.cpp src/assembler.cpp src/optable.cpp include/assembler.hpp include/optable.hpp
	mkdir -p bin
	$(CXX) $(CXXFLAGS) tests/test_assembler.cpp src/assembler.cpp src/optable.cpp -o bin/test_assembler

clean:
	rm -rf bin build
