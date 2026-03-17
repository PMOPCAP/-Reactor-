#pragma once

#include "FileProtocol.h"
#include "network/TcpConnection.h"
#include <string>
#include <fstream>

namespace file_transfer {

class FileSender {
public:
    using ProgressCallback = std::function<void(uint64_t sent, uint64_t total)>;
    
    FileSender(network::TcpConnectionPtr conn);
    ~FileSender();
    
    bool sendFile(const std::string& filePath, ProgressCallback callback = nullptr);
    
private:
    void sendFileHeader();
    void sendNextChunk();
    void handleWriteComplete();
    
    network::TcpConnectionPtr conn_;
    std::string filePath_;
    std::ifstream file_;
    FileProtocol::FileHeader header_;
    uint32_t currentChunk_;
    uint64_t totalSent_;
    ProgressCallback progressCallback_;
};

} // namespace file_transfer