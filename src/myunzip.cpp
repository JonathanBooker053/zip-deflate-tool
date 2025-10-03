#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <sys/stat.h>
#include <sys/types.h>
#include "util.h"

// Function to read a specific number of bytes and convert them to an integer
template <typename T>
T readBytes(std::ifstream& file, std::size_t size) {
    T result = 0;
    for (std::size_t i = 0; i < size; ++i) {
        result |= static_cast<T>(file.get()) << (i * 8);
    }
    return result;
}

// Function to create directories recursively
void createDirectories(const std::string& path) {
    size_t pos = 0;
    while ((pos = path.find_first_of("/\\", pos)) != std::string::npos) {
        std::string dir = path.substr(0, pos++);
        if (!dir.empty() && mkdir(dir.c_str(), 0755) && errno != EEXIST) {
            std::cerr << "Error creating directory " << dir << std::endl;
            return;
        }
    }
}

// Function to extract a file from a zip archive
void extractZip(const std::string& zipName) {
    std::ifstream zipFile(zipName, std::ios::binary);

    if (!zipFile.is_open()) {
        std::cerr << "Error opening zip file." << std::endl;
        return;
    }

    // Read Local File Header
    if (readBytes<uint32_t>(zipFile, 4) != 0x04034b50) {
        std::cerr << "Invalid local file header signature." << std::endl;
        return;
    }

    zipFile.seekg(2, std::ios::cur); // Skip version needed to extract
    zipFile.seekg(2, std::ios::cur); // Skip general purpose bit flag
    uint16_t compressionMethod = readBytes<uint16_t>(zipFile, 2);
    zipFile.seekg(2, std::ios::cur); // Skip last mod file time
    zipFile.seekg(2, std::ios::cur); // Skip last mod file date
    zipFile.seekg(4, std::ios::cur); // Skip crc-32
    uint32_t compressedSize = readBytes<uint32_t>(zipFile, 4);
    zipFile.seekg(4, std::ios::cur); // Skip uncompressed size
    uint16_t fileNameLength = readBytes<uint16_t>(zipFile, 2);
    uint16_t extraFieldLength = readBytes<uint16_t>(zipFile, 2);

    // Read file name
    char* fileName = new char[fileNameLength + 1];
    zipFile.read(fileName, fileNameLength);
    fileName[fileNameLength] = '\0';
    std::string outputFileName(fileName);

    // Create directories if necessary
    createDirectories(outputFileName);

    zipFile.seekg(extraFieldLength, std::ios::cur); // Skip extra field

    // If the compression method is 8 (deflate with fixed Huffman), decompress the data using inflate_fixed_huffman
    if (compressionMethod == 8) {
        // Read compressed file data
        char* compressedData = new char[compressedSize];
        zipFile.read(compressedData, compressedSize);

        // Write compressed file data to a temporary file
        std::string compressedTempFileName = outputFileName + ".deflate";
        std::ofstream tempCompressedFile(compressedTempFileName, std::ios::binary);
        if (!tempCompressedFile.is_open()) {
            std::cerr << "Error creating temporary compressed file." << std::endl;
            delete[] fileName;
            delete[] compressedData;
            return;
        }
        tempCompressedFile.write(compressedData, compressedSize);
        tempCompressedFile.close();

        // Use the inflate_fixed_huffman method to decompress the file
        inflate_fixed_huffman(compressedTempFileName, outputFileName);

        // Clean up
        delete[] compressedData;
    } 
    else if (compressionMethod == 0) {
        // Read uncompressed file data
        char* fileData = new char[compressedSize];
        zipFile.read(fileData, compressedSize);

        // Write file data directly to output
        std::ofstream outputFile(outputFileName, std::ios::binary);
        if (!outputFile.is_open()) {
            std::cerr << "Error creating output file." << std::endl;
            delete[] fileName;
            delete[] fileData;
            return;
        }
        outputFile.write(fileData, compressedSize);
        outputFile.close();

        // Clean up
        delete[] fileData;
    } 
    else {
        std::cerr << "Unsupported compression method: " << compressionMethod << std::endl;
    }

    // Clean up file name buffer
    delete[] fileName;
    
    zipFile.close();
}

// Main function
int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: myunzip <zipname>" << std::endl;
        return 1;
    }

    extractZip(argv[1]);
    return 0;
}