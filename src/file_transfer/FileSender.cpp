#include "file_transfer/FileSender.h"
#include <iostream>
#include <fstream>
#include <filesystem>

namespace file_transfer {

FileSender::FileSender(network::TcpConnectionPtr conn)
    : conn_(conn),
      currentChunk_(0),
      totalSent_(0) {
}

FileSender::~FileSender() {
    if (file_.is_open()) {
        file_.close();
    }
}

bool FileSender::sendFile(const std::string& filePath, ProgressCallback callback) {
    filePath_ = filePath;
    progressCallback_ = callback;
    
    // 检查文件是否存在
    if (!std::filesystem::exists(filePath)) {
        std::cerr << "File not found: " << filePath << std::endl;
        return false;
    }
    
    // 打开文件
    file_.open(filePath, std::ios::binary);
    if (!file_.is_open()) {
        std::cerr << "Failed to open file: " << filePath << std::endl;
        return false;
    }
    
    // 获取文件大小
    file_.seekg(0, std::ios::end);
    header_.fileSize = file_.tellg();
    file_.seekg(0, std::ios::beg);
    
    // 设置文件名
    header_.filename = std::filesystem::path(filePath).filename().string();
    
    // 设置分块大小和总块数
    header_.chunkSize = 65536; // 64KB
    header_.totalChunks = (header_.fileSize + header_.chunkSize - 1) / header_.chunkSize;
    
    // 发送文件头
    sendFileHeader();
    
    return true;
}

void FileSender::sendFileHeader() {
    auto headerData = FileProtocol::encodeFileHeader(header_);
    conn_->send(headerData.data(), headerData.size());
    
    // 开始发送数据块
    sendNextChunk();
}

void FileSender::sendNextChunk() {
    if (currentChunk_ >= header_.totalChunks) {
        // 文件发送完成
        if (progressCallback_) {
            progressCallback_(header_.fileSize, header_.fileSize);
        }
        return;
    }
    
    // 计算当前块的大小
    uint32_t chunkSize = header_.chunkSize;
    if (currentChunk_ == header_.totalChunks - 1) {
        chunkSize = header_.fileSize % header_.chunkSize;
        if (chunkSize == 0) {
            chunkSize = header_.chunkSize;
        }
    }
    
    // 读取文件数据
    std::vector<char> chunkData(chunkSize);
    file_.read(chunkData.data(), chunkSize);
    
    // 计算校验和
    std::string checksum = FileProtocol::calculateChecksum(chunkData.data(), chunkSize);
    
    // 构建块信息
    FileProtocol::ChunkInfo chunkInfo;
    chunkInfo.chunkIndex = currentChunk_;
    chunkInfo.chunkSize = chunkSize;
    chunkInfo.offset = currentChunk_ * header_.chunkSize;
    chunkInfo.checksum = checksum;
    
    // 编码并发送块
    auto encodedChunk = FileProtocol::encodeChunk(chunkInfo, chunkData.data());
    conn_->send(encodedChunk.data(), encodedChunk.size());
    
    // 更新统计信息
    totalSent_ += chunkSize;
    currentChunk_++;
    
    // 回调进度
    if (progressCallback_) {
        progressCallback_(totalSent_, header_.fileSize);
    }
    
    // 设置写完成回调，继续发送下一块
    conn_->setWriteCompleteCallback([this](const network::TcpConnectionPtr&) {
        sendNextChunk();
    });
}

void FileSender::handleWriteComplete() {
    sendNextChunk();
}

} // namespace file_transfer