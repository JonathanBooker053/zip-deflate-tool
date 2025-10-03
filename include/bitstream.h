#ifndef BITSTREAM_H
#define BITSTREAM_H

#include <iostream>
#include <fstream>
#include <stdexcept>
#include <stdint.h>
#include <deque>
#include <cstdint>
#include <string>

class BitStream {
public:
    explicit BitStream(std::ifstream& fin);
    explicit BitStream(std::ofstream& fout);
    explicit BitStream(std::ostream& fout);

    bool read_bit();
    uint32_t read_bits(int num_bits);
    void write_bit(bool bit);
    void write_bits(uint16_t value, int num_bits, bool reverse_order = false);
    void align_to_byte();
    bool is_end_of_stream();
    void flush();
    void flush_remaining();
    void print_current_buffer();

    ~BitStream();

private:
    std::ifstream* fin;
    std::ofstream* fout;
    std::ostream* out;
    int buffer;
    int buffer_size;
    int bit_count;
    int str_segment = 0;
public:
    std::string str_buffer;
};

class BitstreamWriter {
public:
    void write_bit(bool bit);
    void write_bits(uint32_t value, int num_bits, bool reverse_order = false);
    void align_to_byte();
    void write_to_file(const std::string& filename);
    void print_bit_deque();
    void clear();
    
private:
    std::deque<bool> bitDeque;
    uint8_t reverseBits(uint8_t byte);
};


#endif // BITSTREAM_H
