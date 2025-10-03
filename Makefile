# Define the C++ compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -Werror -O3 -Iinclude #-fsanitize=address

# Ensure the bin directory exists
BIN_DIR = bin
$(shell mkdir -p $(BIN_DIR))

# Rule for building object files from source files
bin/%.o: src/%.cpp | $(BIN_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Ensure the bin directory exists
$(BIN_DIR):
	mkdir -p $(BIN_DIR)

# List of object files for common implementation
COMMON_OBJS = bin/bitstream.o bin/util.o

# Target list
all: bin/myunzip0 bin/myzip0 bin/huffman bin/inflate bin/lz77 bin/myzip bin/myunzip

# Target for myunzip0
bin/myunzip0: bin/myunzip0.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ bin/myunzip0.o $(COMMON_OBJS)

# Target for myzip0
bin/myzip0: bin/myzip0.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ bin/myzip0.o $(COMMON_OBJS)

# Target for huffman
bin/huffman: bin/huffman.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ bin/huffman.o $(COMMON_OBJS)

# Target for inflate
bin/inflate: bin/inflate.o $(COMMON_OBJS) 
	$(CXX) $(CXXFLAGS) -o $@ bin/inflate.o $(COMMON_OBJS)

# Target for lz77
bin/lz77: bin/lz77.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ bin/lz77.o $(COMMON_OBJS)

# Target for myzip
bin/myzip: bin/myzip.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ bin/myzip.o $(COMMON_OBJS)

# Target for myunzip
bin/myunzip: bin/myunzip.o $(COMMON_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ bin/myunzip.o $(COMMON_OBJS)

# Clean target to remove compiled binaries
clean:
	rm -f bin/*
.PHONY: clean