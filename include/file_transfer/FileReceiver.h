#pragma once

#include "FileProtocol.h"
#include "network/TcpConnection.h"
#include "network/Buffer.h"
#include <string>
#include <fstream>
#include <unordered_set>

namespace file_transfer {

class FileReceiver {
public:
    using ProgressCallback = std::function<void(uint64_t received, uint64_t total)>;
    using CompleteCallback = std::function<void(bool success, const std::string& filePath)>;
    
    FileReceiver(network::TcpConnectionPtr conn);
    ~FileReceiver();
    
    void startReceiving(const std::string& saveDir, ProgressCallback progressCallback = nullptr, CompleteCallback completeCallback = nullptr);
    void onDataReceived(network::Buffer* buffer);
    
private:
    enum State {
        kWaitingForHeader,
        kReceivingChunks,
        kCompleted
    };
    
    void processHeader(const std::vector<char>& data);
    void processChunk(const std::vector<char>& data);
    bool writeChunkToFile(const FileProtocol::ChunkInfo& info, const std::vector<char>& data);
    void checkCompletion();
    
    network::TcpConnectionPtr conn_;
    std::string saveDir_;
    std::string filePath_;
    std::ofstream file_;
    
    State state_;
    FileProtocol::FileHeader header_;
    
    std::unordered_set<uint32_t> receivedChunks_;
    uint64_t totalReceived_;
    
    ProgressCallback progressCallback_;
    CompleteCallback completeCallback_;
};

} // namespace file_transfer