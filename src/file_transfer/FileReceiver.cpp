#include "file_transfer/FileReceiver.h"
#include <iostream>
#include <fstream>
#include <filesystem>

namespace file_transfer {

FileReceiver::FileReceiver(network::TcpConnectionPtr conn)
    : conn_(conn),
      state_(kWaitingForHeader),
      totalReceived_(0) {
}

FileReceiver::~FileReceiver() {
    if (file_.is_open()) {
        file_.close();
    }
}

void FileReceiver::startReceiving(const std::string& saveDir, ProgressCallback progressCallback, CompleteCallback completeCallback) {
    saveDir_ = saveDir;
    progressCallback_ = progressCallback;
    completeCallback_ = completeCallback;
    
    // 确保保存目录存在
    std::filesystem::create_directories(saveDir);
}

void FileReceiver::onDataReceived(network::Buffer* buffer) {
    while (buffer->readableBytes() > 0) {
        switch (state_) {
        case kWaitingForHeader:
            {
                std::string data = buffer->retrieveAllAsString();
                std::vector<char> headerData(data.begin(), data.end());
                processHeader(headerData);
            }
            break;
        case kReceivingChunks:
            {
                std::string data = buffer->retrieveAllAsString();
                std::vector<char> chunkData(data.begin(), data.end());
                processChunk(chunkData);
            }
            break;
        case kCompleted:
            buffer->retrieveAll();
            break;
        }
    }
}

void FileReceiver::processHeader(const std::vector<char>& data) {
    FileProtocol::FileHeader header;
    
    if (FileProtocol::decodeFileHeader(data, header)) {
        header_ = header;
        
        // 构建文件路径
        filePath_ = saveDir_ + "/" + header.filename;
        
        // 创建文件
        file_.open(filePath_, std::ios::binary | std::ios::trunc);
        if (!file_.is_open()) {
            std::cerr << "Failed to create file: " << filePath_ << std::endl;
            if (completeCallback_) {
                completeCallback_(false, "");
            }
            return;
        }
        
        // 调整文件大小
        file_.seekp(header.fileSize - 1);
        file_.write("", 1);
        file_.seekp(0);
        
        state_ = kReceivingChunks;
        std::cout << "Receiving file: " << header.filename << " (" << header.fileSize << " bytes)" << std::endl;
    }
}

void FileReceiver::processChunk(const std::vector<char>& data) {
    FileProtocol::ChunkInfo chunkInfo;
    std::vector<char> chunkPayload;
    
    if (FileProtocol::decodeChunk(data, chunkInfo, chunkPayload)) {
        // 验证校验和
        std::string checksum = FileProtocol::calculateChecksum(chunkPayload.data(), chunkPayload.size());
        if (checksum != chunkInfo.checksum) {
            std::cerr << "Checksum mismatch for chunk " << chunkInfo.chunkIndex << std::endl;
            return;
        }
        
        // 写入文件
        if (writeChunkToFile(chunkInfo, chunkPayload)) {
            receivedChunks_.insert(chunkInfo.chunkIndex);
            totalReceived_ += chunkInfo.chunkSize;
            
            // 回调进度
            if (progressCallback_) {
                progressCallback_(totalReceived_, header_.fileSize);
            }
            
            // 检查是否完成
            checkCompletion();
        }
    }
}

bool FileReceiver::writeChunkToFile(const FileProtocol::ChunkInfo& info, const std::vector<char>& data) {
    file_.seekp(info.offset);
    file_.write(data.data(), data.size());
    return file_.good();
}

void FileReceiver::checkCompletion() {
    if (receivedChunks_.size() == header_.totalChunks) {
        state_ = kCompleted;
        file_.close();
        
        std::cout << "File received successfully: " << filePath_ << std::endl;
        if (completeCallback_) {
            completeCallback_(true, filePath_);
        }
    }
}

} // namespace file_transfer