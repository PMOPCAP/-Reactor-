#include "file_transfer/FileProtocol.h"
#include <iostream>
#include <cstring>

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wdeprecated-declarations"
#include <openssl/md5.h>
#pragma GCC diagnostic pop

namespace file_transfer {

std::vector<char> FileProtocol::encodeFileHeader(const FileHeader& header) {
    std::vector<char> data;
    uint32_t magic = kHeaderMagic;
    data.insert(data.end(), (char*)&magic, (char*)&magic + sizeof(magic));
    
    uint32_t filenameLen = header.filename.size();
    data.insert(data.end(), (char*)&filenameLen, (char*)&filenameLen + sizeof(filenameLen));
    data.insert(data.end(), header.filename.begin(), header.filename.end());
    
    data.insert(data.end(), (char*)&header.fileSize, (char*)&header.fileSize + sizeof(header.fileSize));
    data.insert(data.end(), (char*)&header.totalChunks, (char*)&header.totalChunks + sizeof(header.totalChunks));
    data.insert(data.end(), (char*)&header.chunkSize, (char*)&header.chunkSize + sizeof(header.chunkSize));
    
    return data;
}

bool FileProtocol::decodeFileHeader(const std::vector<char>& data, FileHeader& header) {
    if (data.size() < sizeof(uint32_t)) {
        return false;
    }
    
    uint32_t magic;
    memcpy(&magic, data.data(), sizeof(magic));
    if (magic != kHeaderMagic) {
        return false;
    }
    
    size_t offset = sizeof(magic);
    if (offset + sizeof(uint32_t) > data.size()) {
        return false;
    }
    
    uint32_t filenameLen;
    memcpy(&filenameLen, data.data() + offset, sizeof(filenameLen));
    offset += sizeof(filenameLen);
    
    if (offset + filenameLen > data.size()) {
        return false;
    }
    
    header.filename.assign(data.data() + offset, data.data() + offset + filenameLen);
    offset += filenameLen;
    
    if (offset + sizeof(uint64_t) + sizeof(uint32_t) + sizeof(uint32_t) > data.size()) {
        return false;
    }
    
    memcpy(&header.fileSize, data.data() + offset, sizeof(header.fileSize));
    offset += sizeof(header.fileSize);
    
    memcpy(&header.totalChunks, data.data() + offset, sizeof(header.totalChunks));
    offset += sizeof(header.totalChunks);
    
    memcpy(&header.chunkSize, data.data() + offset, sizeof(header.chunkSize));
    
    return true;
}

std::vector<char> FileProtocol::encodeChunk(const ChunkInfo& info, const char* data) {
    std::vector<char> chunkData;
    uint32_t magic = kChunkMagic;
    chunkData.insert(chunkData.end(), (char*)&magic, (char*)&magic + sizeof(magic));
    
    chunkData.insert(chunkData.end(), (char*)&info.chunkIndex, (char*)&info.chunkIndex + sizeof(info.chunkIndex));
    chunkData.insert(chunkData.end(), (char*)&info.chunkSize, (char*)&info.chunkSize + sizeof(info.chunkSize));
    chunkData.insert(chunkData.end(), (char*)&info.offset, (char*)&info.offset + sizeof(info.offset));
    
    uint32_t checksumLen = info.checksum.size();
    chunkData.insert(chunkData.end(), (char*)&checksumLen, (char*)&checksumLen + sizeof(checksumLen));
    chunkData.insert(chunkData.end(), info.checksum.begin(), info.checksum.end());
    
    chunkData.insert(chunkData.end(), data, data + info.chunkSize);
    
    return chunkData;
}

bool FileProtocol::decodeChunk(const std::vector<char>& data, ChunkInfo& info, std::vector<char>& chunkData) {
    if (data.size() < sizeof(uint32_t)) {
        return false;
    }
    
    uint32_t magic;
    memcpy(&magic, data.data(), sizeof(magic));
    if (magic != kChunkMagic) {
        return false;
    }
    
    size_t offset = sizeof(magic);
    if (offset + sizeof(uint32_t) + sizeof(uint32_t) + sizeof(uint64_t) > data.size()) {
        return false;
    }
    
    memcpy(&info.chunkIndex, data.data() + offset, sizeof(info.chunkIndex));
    offset += sizeof(info.chunkIndex);
    
    memcpy(&info.chunkSize, data.data() + offset, sizeof(info.chunkSize));
    offset += sizeof(info.chunkSize);
    
    memcpy(&info.offset, data.data() + offset, sizeof(info.offset));
    offset += sizeof(info.offset);
    
    if (offset + sizeof(uint32_t) > data.size()) {
        return false;
    }
    
    uint32_t checksumLen;
    memcpy(&checksumLen, data.data() + offset, sizeof(checksumLen));
    offset += sizeof(checksumLen);
    
    if (offset + checksumLen + info.chunkSize > data.size()) {
        return false;
    }
    
    info.checksum.assign(data.data() + offset, data.data() + offset + checksumLen);
    offset += checksumLen;
    
    chunkData.assign(data.data() + offset, data.data() + offset + info.chunkSize);
    
    return true;
}

std::string FileProtocol::calculateChecksum(const char* data, size_t len) {
    unsigned char md5[MD5_DIGEST_LENGTH];
    #pragma GCC diagnostic push
    #pragma GCC diagnostic ignored "-Wdeprecated-declarations"
    MD5((unsigned char*)data, len, md5);
    #pragma GCC diagnostic pop
    
    char checksum[MD5_DIGEST_LENGTH * 2 + 1];
    for (int i = 0; i < MD5_DIGEST_LENGTH; ++i) {
        sprintf(checksum + i * 2, "%02x", md5[i]);
    }
    checksum[MD5_DIGEST_LENGTH * 2] = '\0';
    
    return checksum;
}

} // namespace file_transfer