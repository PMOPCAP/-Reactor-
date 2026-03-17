#pragma once

#include <vector>
#include <string>
#include <cstddef>

namespace network {

class Buffer {
public:
    static const size_t kCheapPrepend = 8;
    static const size_t kInitialSize = 1024;
    
    Buffer();
    
    size_t readableBytes() const { return writerIndex_ - readerIndex_; }
    size_t writableBytes() const { return buffer_.size() - writerIndex_; }
    size_t prependableBytes() const { return readerIndex_; }
    
    const char* peek() const { return begin() + readerIndex_; }
    
    void retrieve(size_t len);
    void retrieveUntil(const char* end);
    void retrieveAll();
    std::string retrieveAllAsString();
    std::string retrieveAsString(size_t len);
    
    void append(const std::string& str);
    void append(const char* data, size_t len);
    void append(const void* data, size_t len);
    
    void prepend(const void* data, size_t len);
    
    void ensureWritableBytes(size_t len);
    char* beginWrite();
    const char* beginWrite() const;
    void hasWritten(size_t len);
    
    ssize_t readFd(int fd, int* savedErrno);
    
private:
    char* begin() { return &*buffer_.begin(); }
    const char* begin() const { return &*buffer_.begin(); }
    void makeSpace(size_t len);
    
    std::vector<char> buffer_;
    size_t readerIndex_;
    size_t writerIndex_;
};

} // namespace network