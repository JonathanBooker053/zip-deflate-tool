#include <iostream>
#include <fstream>
#include <vector>
#include <string>
#include <cstring>
#include <cstdint>


// Helper function to write data to the file in little-endian format
template <typename T>
void writeData(std::ofstream &file, const T &value, std::size_t size) {
    for (std::size_t i = 0; i < size; ++i) {
        file.put(static_cast<char>((value >> (i * 8)) & 0xFF));
    }
}

// Function to create a basic zip archive
void createZip(const std::string& zipName, const std::string& fileName) {
    std::ifstream inputFile(fileName, std::ios::binary);
    std::ofstream zipFile(zipName, std::ios::binary);

    if (!inputFile.is_open() || !zipFile.is_open()) {
        std::cerr << "Error opening files." << std::endl;
        return;
    }

    // Read file content
    std::vector<char> buffer((std::istreambuf_iterator<char>(inputFile)), std::istreambuf_iterator<char>());
    uint32_t fileSize = buffer.size();
    uint16_t fileNameLength = fileName.size();

    // Write Local File Header
    writeData(zipFile, 0x04034b50, 4); // Local file header signature
    writeData(zipFile, 20, 2);         // Version needed to extract (20)
    writeData(zipFile, 0, 2);          // General purpose bit flag (0)
    writeData(zipFile, 0, 2);          // Compression method (0 - no compression)
    writeData(zipFile, 0, 2);          // File last modification time (0)
    writeData(zipFile, 0, 2);          // File last modification date (0)
    writeData(zipFile, 0xdeadbeef, 4); // CRC-32 (dummy value 0xdeadbeef)
    writeData(zipFile, fileSize, 4);   // Compressed size
    writeData(zipFile, fileSize, 4);   // Uncompressed size
    writeData(zipFile, fileNameLength, 2); // File name length
    writeData(zipFile, 0, 2);          // Extra field length (0)
    zipFile.write(fileName.c_str(), fileName.size()); // File name

    // Write file data
    zipFile.write(buffer.data(), buffer.size());

    // Calculate offset for central directory
    uint32_t centralDirectoryOffset = 4 + 26 + fileName.size() + fileSize;

    // Central Directory Header
    writeData(zipFile, 0x02014b50, 4); // Central file header signature
    writeData(zipFile, 30, 1);         // Specification version (30)
    writeData(zipFile, 65, 1);         // Made by (65 - MS-DOS)
    writeData(zipFile, 20, 2);         // Version needed to extract (20)
    writeData(zipFile, 0, 2);          // General purpose bit flag (0)
    writeData(zipFile, 0, 2);          // Compression method (0 - no compression)
    writeData(zipFile, 0, 2);          // File last modification time (0)
    writeData(zipFile, 0, 2);          // File last modification date (0)
    writeData(zipFile, 0xdeadbeef, 4); // CRC-32 (dummy value 0xdeadbeef)
    writeData(zipFile, fileSize, 4);   // Compressed size
    writeData(zipFile, fileSize, 4);   // Uncompressed size
    writeData(zipFile, fileNameLength, 2); // File name length
    writeData(zipFile, 0, 2);          // Extra field length (0)
    writeData(zipFile, 0, 2);          // File comment length (0)
    writeData(zipFile, 0, 2);          // Disk number start (0)
    writeData(zipFile, 1, 2);          // Internal file attributes (1)
    writeData(zipFile, 1, 4);          // External file attributes (1)
    writeData(zipFile, 0, 4);          // Relative offset of local header (0)
    zipFile.write(fileName.c_str(), fileName.size()); // File name

    // End of Central Directory Record
    writeData(zipFile, 0x06054b50, 4); // End of central dir signature
    writeData(zipFile, 0, 2);          // Number of this disk (0)
    writeData(zipFile, 0, 2);          // Disk with start of central directory (0)
    writeData(zipFile, 1, 2);          // Total number of entries in central dir on this disk (1)
    writeData(zipFile, 1, 2);          // Total number of entries in the central dir (1)
    writeData(zipFile, 46 + fileName.size(), 4); // Size of central directory
    writeData(zipFile, centralDirectoryOffset, 4); // Offset of start of central directory
    writeData(zipFile, 0, 2);          // .ZIP file comment length (0)

    inputFile.close();
    zipFile.close();
}

// Main function
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: myzip0 <zipname> <filename>" << std::endl;
        return 1;
    }

    createZip(argv[1], argv[2]);
    return 0;
}
