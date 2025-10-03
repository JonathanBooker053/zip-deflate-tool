#include "bitstream.h"
#include <bitset>
#include <iostream>
#include <iomanip>
#include <vector>
#include <stdexcept>

constexpr int MAX_BUFFER_BITS = 64;  // Buffer size to hold up to 64 bits

BitStream::BitStream(std::ifstream& fin) 
    : fin(&fin), fout(nullptr), out(nullptr), buffer(0), buffer_size(0), bit_count(0), str_buffer(""){}

BitStream::BitStream(std::ofstream& fout) 
    : fin(nullptr), fout(&fout), out(nullptr), buffer(0), buffer_size(0), bit_count(0), str_buffer(""){}

BitStream::BitStream(std::ostream& output) 
    : fin(nullptr), fout(nullptr), out(&output), buffer(0), buffer_size(0), bit_count(0), str_buffer(""){}

bool BitStream::read_bit() {
    if (buffer_size == 0) {
        buffer = fin->get();
        if (buffer == EOF) throw std::runtime_error("Unexpected end of file");
        buffer_size = 8;
    }
    bool bit = buffer & 1;
    buffer >>= 1;
    buffer_size--;
    return bit;
}

uint32_t BitStream::read_bits(int num_bits) {
    uint32_t value = 0;
    for (int i = 0; i < num_bits; i++) {
        value |= (read_bit() << i);
    }
    return value;
}

void BitStream::write_bit(bool bit) {
    // Shift the buffer to the left and insert the bit
    buffer |= (static_cast<uint64_t>(bit) << buffer_size); 
    buffer_size++;

    // Flush the buffer if it has 8 or more bits
    if (buffer_size >= 8) {
        flush();
    }
}

void BitStream::write_bits(uint16_t value, int num_bits, bool reverse_order) {
    if (reverse_order) {
        for (int i = 0; i < num_bits; i++) {
            bool bit = (value >> i) & 1;
            write_bit(bit);
        }
    } else {
        for (int i = num_bits - 1; i >= 0; i--) {
            bool bit = (value >> i) & 1;
            write_bit(bit);
        }
    }
}

void BitStream::align_to_byte() {
    if (buffer_size > 0 && buffer_size % 8 != 0) {
        write_bits(0, 8 - (buffer_size % 8), false);
    }
}

void BitStream::flush() {
    while (buffer_size >= 8) {
        // Write the first 8 bits from the buffer to the output stream
        uint8_t byte = static_cast<uint8_t>(buffer & 0xFF);
        if (fout) {
            fout->put(byte);
        } else if (out) {
            out->put(byte);
        }
        
        // Shift the buffer to remove the written byte
        buffer >>= 8;
        buffer_size -= 8;
    }
}

void BitStream::flush_remaining() {
    if (buffer_size > 0) {
        // Flush any remaining bits in the buffer
        uint8_t byte = static_cast<uint8_t>(buffer & 0xFF);
        if (fout) {
            fout->put(byte);
        } else if (out) {
            out->put(byte);
        }

        // Reset buffer and buffer_size
        buffer = 0;
        buffer_size = 0;
    }
}

bool BitStream::is_end_of_stream() {
    return fin->peek() == EOF;
}

BitStream::~BitStream() {
    if (fout) {
        flush_remaining();  // Flush remaining bits when the stream ends
    }
}

void BitStream::print_current_buffer() {
    std::string bitset_str;
    for (int i = buffer_size - 1; i >= 0; i--) {
        bitset_str += ((buffer & (1UL << i)) ? '1' : '0');
    }
    for (int i = 0; i < 8 - buffer_size; i++) {
        bitset_str = 'X' + bitset_str;
    }
    std::cout << "str_buffer: \n" << str_buffer << " " << bitset_str << std::endl;
}

// Method to write a single bit (0 or 1) to the deque
void BitstreamWriter::write_bit(bool bit) {
    bitDeque.push_back(bit);  // Store the bit in the deque
}

// Method to write multiple bits (from a uint32_t) to the deque
void BitstreamWriter::write_bits(uint32_t value, int num_bits, bool reverse_order) {
    if (reverse_order) {
        // Write bits LSB to MSB
        for (int i = 0; i < num_bits; ++i) {
            bool bit = (value >> i) & 1;
            write_bit(bit);
        }
    } else {
        // Write bits MSB to LSB
        for (int i = num_bits - 1; i >= 0; --i) {
            bool bit = (value >> i) & 1;
            write_bit(bit);
        }
    }
}

// Method to align to the next byte boundary by adding padding bits (0s)
void BitstreamWriter::align_to_byte() {
    while (bitDeque.size() % 8 != 0) {
        write_bit(0);  // Add padding bits (zeros) until byte boundary
    }
}

// Reverse bits in a byte (used for writing in little-endian format)
uint8_t BitstreamWriter::reverseBits(uint8_t byte) {
    uint8_t reversed = 0;
    for (int i = 0; i < 8; ++i) {
        reversed <<= 1;           // Shift reversed left by 1 to make space for the next bit
        reversed |= (byte & 1);   // Extract the least significant bit of byte and add it to reversed
        byte >>= 1;               // Shift byte right by 1 to process the next bit
    }
    return reversed;
}

// Function to convert the deque of bits into bytes and write to binary file
void BitstreamWriter::write_to_file(const std::string& filename) {
    std::ofstream outfile(filename, std::ios::binary);
    if (!outfile.is_open()) {
        throw std::runtime_error("Unable to open file");
    }

    uint8_t byte = 0;
    int bit_count = 0;

    // Iterate through the deque and form bytes from the bits
    for (bool bit : bitDeque) {
        byte = (byte << 1) | bit;  // Shift the byte left and add the bit
        bit_count++;

        // If we have accumulated 8 bits, write the byte to the file
        if (bit_count == 8) {
            outfile.put(reverseBits(byte));  // Reverse bits before writing if necessary
            byte = 0;
            bit_count = 0;
        }
    }

    // If there are any remaining bits (less than 8), pad the last byte with 0s
    if (bit_count > 0) {
        byte <<= (8 - bit_count);  // Pad remaining bits with 0s
        outfile.put(reverseBits(byte));
    }

    outfile.close();
}

// Optional method to clear the deque after writing to file
void BitstreamWriter::clear() {
    bitDeque.clear();  // Clear the deque for reuse
}

void BitstreamWriter::print_bit_deque() {
    for(size_t i = 0; i < bitDeque.size(); i++){
        if(i % 8 == 0) std::cout << " ";
        std::cout << (bitDeque[i] ? '1' : '0');
    }
    std::cout << std::endl; // Newline after printing the deque
}