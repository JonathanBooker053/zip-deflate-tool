#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
#include <string>
#include <unordered_map>
#include "bitstream.h"
#include "util.h"

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: " << argv[0] << " <filename>" << std::endl;
        return 1;
    }

    std::string filename = argv[1];
    std::string lz77_file = filename + ".lz77";
    std::string deflate_file = filename + ".deflate";

    lz77_baseline(filename);
    std::vector<lz77_token> tokens = process_lz77_file(lz77_file);

    huffman_encode_lz77(tokens, deflate_file);

    return 0;
}