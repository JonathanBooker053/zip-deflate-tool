#include <iostream>
#include <fstream>
#include <string>
#include <cstdint>
#include <sys/stat.h>
#include <sys/types.h>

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

    // Adjust output file name if necessary
    if (compressionMethod == 8) {
        outputFileName += ".deflate";
    }

    zipFile.seekg(extraFieldLength, std::ios::cur); // Skip extra field

    // Read file data
    char* fileData = new char[compressedSize];
    zipFile.read(fileData, compressedSize);

    // Write file data to output file
    std::ofstream outputFile(outputFileName, std::ios::binary);
    if (!outputFile.is_open()) {
        std::cerr << "Error creating output file." << std::endl;
        delete[] fileName;
        delete[] fileData;
        return;
    }
    outputFile.write(fileData, compressedSize);

    delete[] fileName;
    delete[] fileData;
    
    zipFile.close();
    outputFile.close();
}

// Main function
int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Usage: myunzip0 <zipname>" << std::endl;
        return 1;
    }

    extractZip(argv[1]);
    return 0;
}
