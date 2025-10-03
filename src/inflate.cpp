#include "util.h"
#include <iostream>
#include <fstream>


int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <input_file.deflate>" << std::endl;
        return 1;
    }

    std::string input_file = argv[1];
    std::string output_file = input_file.substr(0, input_file.size() - 8); // Remove .deflate

    try {
        inflate_fixed_huffman(input_file, output_file);
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
