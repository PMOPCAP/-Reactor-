#pragma once

#include <string>
#include <vector>
#include <cstdint>

namespace file_transfer {

class FileProtocol {
public:
    struct FileHeader {
        std::string filename;
        uint64_t fileSize;
        uint32_t totalChunks;
        uint32_t chunkSize;
    };
    
    struct ChunkInfo {
        uint32_t chunkIndex;
        uint32_t chunkSize;
        uint64_t offset;
        std::string checksum;
    };
    
    static const uint32_t kHeaderMagic = 0x46545001; // FTP1
    static const uint32_t kChunkMagic = 0x46544301; // FTC1
    
    static std::vector<char> encodeFileHeader(const FileHeader& header);
    static bool decodeFileHeader(const std::vector<char>& data, FileHeader& header);
    
    static std::vector<char> encodeChunk(const ChunkInfo& info, const char* data);
    static bool decodeChunk(const std::vector<char>& data, ChunkInfo& info, std::vector<char>& chunkData);
    
    static std::string calculateChecksum(const char* data, size_t len);
};

} // namespace file_transfer