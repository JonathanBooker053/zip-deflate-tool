#include "util.h"

HuffmanNode::HuffmanNode() : freq(0), left(nullptr), right(nullptr), symbol(-1) {}

HuffmanNode::HuffmanNode(int symbol, unsigned freq) : freq(freq), left(nullptr), right(nullptr), symbol(symbol) {}

bool HuffmanNode::is_internal() const {
    return left != nullptr || right != nullptr;
}

HuffmanTree::HuffmanTree(const std::vector<int>& code_lengths) {
    root = new HuffmanNode();
    build_tree(code_lengths);
    generate_codes(root, 0, 0);
    // Log the code map
    for (const auto& [symbol, code_pair] : code_map) {
        std::cout << "Symbol: " << symbol << ", Code: " << std::bitset<16>(code_pair.first) << ", Length: " << code_pair.second << std::endl;
    }
}

HuffmanTree::HuffmanTree(const std::unordered_map<int, unsigned>& freq_map) {
    build_tree(freq_map);
    generate_codes(root, 0, 0);
}

HuffmanTree::~HuffmanTree() {
    delete_tree(root);
}

void HuffmanTree::build_tree(const std::vector<int>& code_lengths) {
    std::vector<HuffmanNode*> nodes(288, nullptr);
    for (int i = 0; i < 288; i++) {
        nodes[i] = new HuffmanNode();
    }

    int code = 0;
    for (int len = 1; len <= 15; len++) {
        for (size_t i = 0; i < code_lengths.size(); i++) {
            if (code_lengths[i] == len) {
                HuffmanNode* node = root;
                for (int j = len - 1; j >= 0; j--) {
                    if ((code >> j) & 1) {
                        if (!node->right) node->right = new HuffmanNode();
                        node = node->right;
                    } else {
                        if (!node->left) node->left = new HuffmanNode();
                        node = node->left;
                    }
                }
                node->symbol = i;
                code++;
            }
        }
        code <<= 1;
    }

    for (auto node : nodes) {
        delete node;
    }
}

void HuffmanTree::build_tree(const std::unordered_map<int, unsigned>& freq_map) {
    auto compare = [](HuffmanNode* lhs, HuffmanNode* rhs) {
        return lhs->freq > rhs->freq;
    };
    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, decltype(compare)> minHeap(compare);

    for (const auto& pair : freq_map) {
        minHeap.push(new HuffmanNode(pair.first, pair.second));
    }

    while (minHeap.size() != 1) {
        HuffmanNode* left = minHeap.top();
        minHeap.pop();
        HuffmanNode* right = minHeap.top();
        minHeap.pop();

        HuffmanNode* internal = new HuffmanNode(-1, left->freq + right->freq);
        internal->left = left;
        internal->right = right;

        minHeap.push(internal);
    }

    root = minHeap.top();
    minHeap.pop();
}

void HuffmanTree::generate_codes(HuffmanNode* node, int code, int length) {
    if (!node) return;
    if (!node->is_internal()) {
        code_map[node->symbol] = {code, length};
    } else {
        generate_codes(node->left, (code << 1), length + 1);
        generate_codes(node->right, (code << 1) | 1, length + 1);
    }
}

void HuffmanTree::delete_tree(HuffmanNode* node) {
    if (node) {
        delete_tree(node->left);
        delete_tree(node->right);
        delete node;
    }
}

int HuffmanTree::get_code(int symbol) const {
    auto it = code_map.find(symbol);
    if (it != code_map.end()) {
        return it->second.first;
    }
    throw std::runtime_error("Symbol not found in Huffman Tree");
}

int HuffmanTree::get_length(int symbol) const {
    auto it = code_map.find(symbol);
    if (it != code_map.end()) {
        return it->second.second;
    }
    throw std::runtime_error("Symbol not found in Huffman Tree");
}

int HuffmanTree::decode_symbol(BitStream& bit_stream) const {
    HuffmanNode* node = root;
    while (node->is_internal()) {
        bool bit = bit_stream.read_bit();
        node = bit ? node->right : node->left;
    }
    return node->symbol;
}

void HuffmanTree::encode_symbol(BitStream& bit_stream, int symbol) const {
    auto it = code_map.find(symbol);
    if (it == code_map.end()) {
        std::cerr << "Error: Symbol " << symbol << " not found in Huffman tree" << std::endl;
        throw std::runtime_error("Symbol not found in Huffman tree");
    }

    int code = it->second.first;
    int length = it->second.second;

    std::cout << "Encoding symbol: " << symbol << ", Code: " << std::bitset<16>(code) << ", Length: " << length << std::endl;
    bit_stream.write_bits(code, length);
}

// Helper function to recursively print the Huffman tree
void print_tree_helper(HuffmanNode* node, int depth) {
    if (node == nullptr) {
        return;
    }

    // Print the right subtree
    print_tree_helper(node->right, depth + 1);

    // Print the current node
    for (int i = 0; i < depth; ++i) {
        std::cout << "    ";
    }
    if (node->is_internal()) {
        std::cout << "[*] (freq: " << node->freq << ")\n";
    } else {
        std::cout << "[" << node->symbol << "] (freq: " << node->freq << ")\n";
    }

    // Print the left subtree
    print_tree_helper(node->left, depth + 1);
}

// Function to print the Huffman tree
void HuffmanTree::print_tree() {
    print_tree_helper(root, 0);
}

void HuffmanTree::print_map() {
    for (const auto& entry : code_map) {
        int symbol = entry.first;
        int code = entry.second.first;
        int length = entry.second.second;

        std::cout << "Symbol: " << symbol 
                  << " Code: " << std::bitset<16>(code).to_string().substr(16 - length) 
                  << " Length: " << length << std::endl;
    }
}

// Function to add sequences to the hash table
void add_to_hash_table(std::unordered_map<std::string, std::deque<int>>& hash_table, const std::deque<char>& buffer, int pos) {
    if (static_cast<size_t>(pos + 2) < buffer.size()) {
        std::string key(buffer.begin() + pos, buffer.begin() + pos + 3);
        int window_start = std::max(0, pos - WINDOW_SIZE);
        // Remove positions that are out of the sliding window
        while (!hash_table[key].empty() && hash_table[key].back() < window_start) {
            hash_table[key].pop_back();
        }
        hash_table[key].push_front(pos);
    }
}

// Function to find the longest match within the sliding window
std::tuple<int, int> find_longest_match(const std::unordered_map<std::string, std::deque<int>>& hash_table, const std::deque<char>& buffer, int pos) {
    const int MAX_MATCH_LENGTH = 258;  // Define the maximum match length
    int best_match_length = 0;
    int best_match_distance = 0;

    // Ensure there are at least 3 characters to form a key
    if (static_cast<size_t>(pos + 2) >= buffer.size()) {
        return {0, 0};
    }

    // Create a key from the current position
    std::string key(buffer.begin() + pos, buffer.begin() + pos + 3);
    auto it = hash_table.find(key);

    if (it != hash_table.end()) {
        for (auto match_pos : it->second) {
            // // Ensure the match is within the sliding window
            if (pos - match_pos > WINDOW_SIZE) {
                continue;
            }
            // Calculate the match length
            int match_length = 0;
            while (match_length < MAX_MATCH_LENGTH &&
                   static_cast<size_t>(pos + match_length) < buffer.size() &&
                   static_cast<size_t>(match_pos + match_length) < buffer.size() &&
                   buffer[match_pos + match_length] == buffer[pos + match_length]) {
                match_length++;
            }

            // Update the best match if the current match is longer
            if (match_length > best_match_length) {
                best_match_length = match_length;
                best_match_distance = pos - match_pos;
            }
        }
    }

    return {best_match_length, best_match_distance};
}

std::string HuffmanCodes(const std::string& data) {
    std::unordered_map<int, unsigned> freq;

    for (char ch : data) {
        freq[ch]++;
    }

    HuffmanTree huffman_tree(freq);
    huffman_tree.print_map();

    std::unordered_map<int, std::string> huffman_code_map;
    for (const auto& entry : huffman_tree.code_map) {
        int symbol = entry.first;
        int code = entry.second.first;
        int length = entry.second.second;
        huffman_code_map[symbol] = std::bitset<16>(code).to_string().substr(16 - length);
    }

    std::string encoded_data;
    for (char ch : data) {
        encoded_data += huffman_code_map[ch];
    }

    return encoded_data;
}

void lz77_baseline(const std::string& input_file) {
    // const int WINDOW_SIZE = 32768;  // Define the sliding window size

    std::ifstream fin(input_file, std::ios::binary);
    if (!fin.is_open()) {
        throw std::runtime_error("Failed to open input file.");
    }

    std::deque<char> buffer((std::istreambuf_iterator<char>(fin)), std::istreambuf_iterator<char>());
    fin.close();

    std::unordered_map<std::string, std::deque<int>> hash_table;
    std::ofstream fout(input_file + ".lz77", std::ios::binary);
    if (!fout.is_open()) {
        throw std::runtime_error("Failed to open output file.");
    }

    int current_position = 0;

    while (static_cast<size_t>(current_position) < buffer.size()) {
        int best_match_length = 0;
        int best_match_distance = 0;

        if (static_cast<size_t>(current_position + 2) < buffer.size()) {
            std::tie(best_match_length, best_match_distance) = find_longest_match(hash_table, buffer, current_position);
        }

        if (best_match_length >= 3) {
            fout << '<' << best_match_length << ',' << best_match_distance << '>';
            for (int i = 0; i < best_match_length; ++i) {
                add_to_hash_table(hash_table, buffer, current_position + i);
            }
            current_position += best_match_length;
        } else {
            fout << buffer[current_position];
            add_to_hash_table(hash_table, buffer, current_position);
            current_position++;
        }
    }

    fout.close();
}


void print_lz77_token(const lz77_token& token) {
    // Check if 'c' is a literal character or part of a token
    if (token.c != 0) {
        std::cout << "Literal character: " << static_cast<char>(token.c) << std::endl;
    } else {
        std::cout << "Token - Length: " << token.len 
                  << ", Distance: " << token.dist << std::endl;
    }
}

// Arrays for lengths and distances
static const int base_length[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
static const int extra_bits[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};
static const int base_distance[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
static const int extra_bits_distance[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

void encode_fixed_literal(BitstreamWriter& bit_stream, int literal) {
    if (literal <= 143) {
        bit_stream.write_bits(0b00110000 + literal, 8);
    } else if (literal <= 255) {
        bit_stream.write_bits(0b110010000 + (literal - 144), 9);
    } else if (literal <= 279) {
        bit_stream.write_bits(0b0000000 + (literal - 256), 7);  // End-of-block
    } else if (literal <= 287) {
        bit_stream.write_bits(0b11000000 + (literal - 280), 8);  
    }
}

// Function to return the length code for a given length
int get_length_code(int length) {
    if (length == 258) return 285;
    for (int i = 0; i < 28; ++i) {
        if (length >= base_length[i] && length < base_length[i] + (1 << extra_bits[i])) {
            return 257 + i;
        }
    }
    return -1;
}

// Function to return the extra value for a given length
int get_length_extra_value(int length) {
    if (length == 258) return 0;
    for (int i = 0; i < 28; ++i) {
        if (length >= base_length[i] && length < base_length[i] + (1 << extra_bits[i])) {
            return length - base_length[i];
        }
    }
    return -1;
}

// Function to encode length
void encode_length(BitstreamWriter& bit_stream, int length) {
    int length_code = get_length_code(length);
    int extra_value = get_length_extra_value(length);
    int extra_bit_len = extra_bits[length_code - 257]; // Use the extra bits for the length code

    encode_fixed_literal(bit_stream, length_code);

    if (extra_bit_len > 0) {
        bit_stream.write_bits(extra_value, extra_bit_len, true);
    }
    std::cout << "Length code: " << length_code << ", Extra value: " << extra_value << std::endl;
}

// Function to return the distance code for a given distance
int get_distance_code(int distance) {
    for (int i = 0; i < 30; ++i) {
        if (distance >= base_distance[i] && distance < base_distance[i] + (1 << extra_bits_distance[i])) {
            return i;
        }
    }
    return -1;
}

// Function to return the extra value for a given distance
int get_distance_extra_value(int distance) {
    for (int i = 0; i < 30; ++i) {
        if (distance >= base_distance[i] && distance < base_distance[i] + (1 << extra_bits_distance[i])) {
            return distance - base_distance[i];
        }
    }
    return -1;
}

// Function to encode distance
void encode_distance(BitstreamWriter& bit_stream, int distance) {
    int distance_code = get_distance_code(distance);
    int extra_value = get_distance_extra_value(distance);
    int extra_bit_len = extra_bits_distance[distance_code]; // Use extra bits for distance code

    // Write the distance code (always 5 bits for distance)
    bit_stream.write_bits(distance_code, 5);

    // Write the extra bits for the distance if necessary
    if (extra_bit_len > 0) {
        bit_stream.write_bits(extra_value, extra_bit_len, true);
    }

    std::cout << "Distance code: " << distance_code << ", Extra value: " << extra_value
              << ", Extra bit length: " << extra_bit_len << std::endl;
}


std::vector<lz77_token> process_lz77_file(const std::string& filePath) {
    std::ifstream file(filePath, std::ios::binary);  // Open file in binary mode
    std::vector<lz77_token> tokens;

    if (!file.is_open()) {
        std::cerr << "Error: Could not open file " << filePath << std::endl;
        return tokens;
    }

    // Read file content into a binary buffer
    std::string content((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());

    size_t i = 0;
    while (i < content.size()) {
        if (content[i] == '<') {
            size_t end = content.find('>', i);
            if (end == std::string::npos) {
                std::cerr << "Error: Malformed input, missing '>' at position " << i << std::endl;

                // Treat this as a single character token
                lz77_token t;
                t.is_char = true;
                t.c = static_cast<uint8_t>(content[i]);
                t.dist = 0;
                t.len = 0;
                tokens.push_back(t);
                i++;  // Move to the next character
                continue;
            }

            std::string token = content.substr(i + 1, end - i - 1);
            std::istringstream tokenStream(token);
            uint16_t dist = 0, len = 0;
            char comma = '\0';

            tokenStream >> len >> comma >> dist;

            // If parsing fails, treat the entire thing as a character
            if (tokenStream.fail() || comma != ',') {
                std::cerr << "Error: Malformed token " << token << " at position " << i << std::endl;

                // Treat the first character as a single character token
                lz77_token t;
                t.is_char = true;
                t.c = static_cast<uint8_t>(content[i]);
                t.dist = 0;
                t.len = 0;
                tokens.push_back(t);
                i++;  // Move to the next character
                continue;
            }

            // If token is valid, proceed as normal
            lz77_token t;
            t.is_char = false;
            t.c = 0;
            t.dist = static_cast<uint16_t>(dist);
            t.len = static_cast<uint16_t>(len);
            tokens.push_back(t);
            i = end + 1;  // Move past the token
        } else {
            // Process a regular character
            lz77_token t;
            t.is_char = true;
            t.c = static_cast<uint8_t>(content[i]);
            t.dist = 0;
            t.len = 0;
            tokens.push_back(t);
            i++;  // Move to the next character
        }
    }
    return tokens;
}

void huffman_encode_lz77(const std::vector<lz77_token>& tokens, const std::string& output_file) {
    BitstreamWriter bit_stream;

    bit_stream.write_bits(0b1, 1);  // BFINAL = 1 (this is the last block)
    bit_stream.write_bits(0b10, 2);  // BTYPE = 10 (fixed Huffman codes)

    for (const auto& token : tokens) {
        print_lz77_token(token);
        if (token.is_char) {
            encode_fixed_literal(bit_stream, token.c);
        } else {
            encode_length(bit_stream, token.len);
            encode_distance(bit_stream, token.dist);
        }
    }

    encode_fixed_literal(bit_stream, 256); // End of block
    bit_stream.align_to_byte();
    bit_stream.write_to_file(output_file);
}


void deflate(const std::string& filename){
    std::string lz77_file = filename + ".lz77";
    std::string deflate_file = filename + ".deflate";

    lz77_baseline(filename);
    std::vector<lz77_token> tokens = process_lz77_file(lz77_file);

    huffman_encode_lz77(tokens, deflate_file);
}

void copy_match(std::vector<char>& output_buffer, int length, int distance) {
    int buffer_size = output_buffer.size();
    int start_pos = buffer_size - distance;
    for (int i = 0; i < length; ++i) {
        output_buffer.push_back(output_buffer[start_pos + i]);
    }
}

int decode_length(BitStream& bit_stream, int length_code) {
    static const int base_length[29] = {3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258};
    static const int extra_bits[29] = {0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0};

    int base = base_length[length_code - 257];
    int extra = bit_stream.read_bits(extra_bits[length_code - 257]);
    return base + extra;
}

int decode_distance(BitStream& bit_stream, int distance_code) {
    static const int base_distance[30] = {1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577};
    static const int extra_bits[30] = {0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13};

    int base = base_distance[distance_code];
    int extra = bit_stream.read_bits(extra_bits[distance_code]);
    return base + extra;
}

void decode_fixed_huffman_block(BitStream& bit_stream, std::vector<char>& output_buffer) {
    std::vector<int> fixed_lit_len_code_lengths(288, 8);
    for (int i = 144; i < 256; ++i) fixed_lit_len_code_lengths[i] = 9;
    for (int i = 256; i < 280; ++i) fixed_lit_len_code_lengths[i] = 7;
    for (int i = 280; i < 288; ++i) fixed_lit_len_code_lengths[i] = 8;

    std::vector<int> fixed_dist_code_lengths(32, 5);

    HuffmanTree lit_len_tree(fixed_lit_len_code_lengths);
    HuffmanTree dist_tree(fixed_dist_code_lengths);

    while (true) {
        int symbol = lit_len_tree.decode_symbol(bit_stream);

        if (symbol < 256) {
            output_buffer.push_back(symbol);
        } else if (symbol == 256) {
            break;
        } else {
            int length = decode_length(bit_stream, symbol);
            int distance_code = dist_tree.decode_symbol(bit_stream);
            int distance = decode_distance(bit_stream, distance_code);

            copy_match(output_buffer, length, distance);
        }
    }
}

void decode_dynamic_huffman_block(BitStream& bit_stream, std::vector<char>& output_buffer) {
    int HLIT = bit_stream.read_bits(5) + 257;
    int HDIST = bit_stream.read_bits(5) + 1;
    int HCLEN = bit_stream.read_bits(4) + 4;

    std::vector<int> code_length_code_lengths(19, 0);
    std::vector<int> code_length_order = {16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};
    for (int i = 0; i < HCLEN; ++i) {
        code_length_code_lengths[code_length_order[i]] = bit_stream.read_bits(3);
    }

    HuffmanTree code_length_tree(code_length_code_lengths);

    std::vector<int> lit_len_code_lengths(HLIT, 0);
    std::vector<int> dist_code_lengths(HDIST, 0);
    for (int i = 0; i < HLIT + HDIST;) {
        int symbol = code_length_tree.decode_symbol(bit_stream);
        if (symbol < 16) {
            if (i < HLIT) lit_len_code_lengths[i++] = symbol;
            else dist_code_lengths[i++ - HLIT] = symbol;
        } else if (symbol == 16) {
            int repeat = bit_stream.read_bits(2) + 3;
            int value = i > 0 ? (i < HLIT ? lit_len_code_lengths[i - 1] : dist_code_lengths[i - HLIT - 1]) : 0;
            for (int j = 0; j < repeat && i < HLIT + HDIST; ++j) {
                if (i < HLIT) lit_len_code_lengths[i++] = value;
                else dist_code_lengths[i++ - HLIT] = value;
            }
        } else if (symbol == 17) {
            int repeat = bit_stream.read_bits(3) + 3;
            for (int j = 0; j < repeat && i < HLIT + HDIST; ++j) {
                if (i < HLIT) lit_len_code_lengths[i++] = 0;
                else dist_code_lengths[i++ - HLIT] = 0;
            }
        } else if (symbol == 18) {
            int repeat = bit_stream.read_bits(7) + 11;
            for (int j = 0; j < repeat && i < HLIT + HDIST; ++j) {
                if (i < HLIT) lit_len_code_lengths[i++] = 0;
                else dist_code_lengths[i++ - HLIT] = 0;
            }
        }
    }

    HuffmanTree lit_len_tree(lit_len_code_lengths);
    HuffmanTree dist_tree(dist_code_lengths);

    while (true) {
        int symbol = lit_len_tree.decode_symbol(bit_stream);

        if (symbol < 256) {
            output_buffer.push_back(symbol);
        } else if (symbol == 256) {
            break;
        } else {
            int length = decode_length(bit_stream, symbol);
            int distance_code = dist_tree.decode_symbol(bit_stream);
            int distance = decode_distance(bit_stream, distance_code);

            copy_match(output_buffer, length, distance);
        }
    }
}

void inflate_fixed_huffman(const std::string& input_file, const std::string& output_file) {
    std::ifstream fin(input_file, std::ios::binary);
    if (!fin) {
        throw std::runtime_error("Unable to open input file");
    }

    std::vector<char> output_buffer;
    BitStream bit_stream(fin);

    while (!bit_stream.is_end_of_stream()) {
        bool BFINAL = bit_stream.read_bit();
        int BTYPE = bit_stream.read_bits(2);

        if (BTYPE == 0) {
            // No compression (not required in the task)
            continue;
        } else if (BTYPE == 1) {
            decode_fixed_huffman_block(bit_stream, output_buffer);
        } else if (BTYPE == 2) {
            decode_dynamic_huffman_block(bit_stream, output_buffer);
        } else {
            throw std::runtime_error("Invalid BTYPE value");
        }

        if (BFINAL) {
            break;
        }
    }

    std::ofstream fout(output_file, std::ios::binary);
    if (!fout) {
        throw std::runtime_error("Unable to open output file");
    }
    fout.write(output_buffer.data(), output_buffer.size());
}
