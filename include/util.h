#ifndef UTIL_H
#define UTIL_H

#define WINDOW_SIZE 32768
#define LINE_LENGTH 258

#include <vector>
#include <stdexcept>
#include <stdint.h>
#include <iostream>
#include <fstream>
#include <vector>
#include <unordered_map>
#include <string>
#include <tuple>
#include <deque>
#include <sstream>
#include <bitset>
#include <queue>
#include "bitstream.h"

class Symbol {
public:
    bool is_literal;
    int literal;  // For literal characters
    int length, distance;  // For length-distance pairs

    // Constructor for literal
    Symbol(int literal) : is_literal(true), literal(literal), length(0), distance(0) {}

    // Constructor for length-distance pair
    Symbol(int length, int distance) : is_literal(false), literal(0), length(length), distance(distance) {}
};

// HuffmanNode structure representing a node in the Huffman tree
struct HuffmanNode {
    unsigned freq;
    HuffmanNode* left;
    HuffmanNode* right;
    int symbol;

    HuffmanNode();
    HuffmanNode(int symbol, unsigned freq);
    bool is_internal() const;
};

typedef struct lz77_token {
    bool is_char;
    uint8_t c;   // Literal character or 0 if a token
    uint16_t len; // Length for the token
    uint16_t dist; // Distance for the token
} lz77_token;

// HuffmanTree class to manage the Huffman tree and encoding/decoding operations
class HuffmanTree {
public:
    explicit HuffmanTree(const std::vector<int>& code_lengths);
    explicit HuffmanTree(const std::unordered_map<int, unsigned>& freq_map);
    ~HuffmanTree();

    std::unordered_map<int, std::pair<int, int>> code_map; // symbol -> (code, length)

    int get_code(int symbol) const;
    int get_length(int symbol) const;
    int decode_symbol(BitStream& bit_stream) const;
    void encode_symbol(BitStream& bit_stream, int symbol) const;
    void print_tree();
    void print_map();
private:
    HuffmanNode* root;

    void build_tree(const std::vector<int>& code_lengths);
    void build_tree(const std::unordered_map<int, unsigned>& freq_map);
    void delete_tree(HuffmanNode* node);
    void generate_codes(HuffmanNode* node, int code, int length);
};

// Function to perform LZ77 baseline compression
void lz77_baseline(const std::string& input_file);
std::vector<Symbol> lz77_with_symbols(const std::string& input_file);

// Function to encode literals using Huffman codes
std::string HuffmanCodes(const std::string& data);

std::vector<lz77_token> process_lz77_file(const std::string& filePath);

void huffman_encode_lz77(const std::vector<lz77_token>& tokens, const std::string& output_file);

void deflate(const std::string& filename);

void inflate_fixed_huffman(const std::string& input_file, const std::string& output_file);
#endif
