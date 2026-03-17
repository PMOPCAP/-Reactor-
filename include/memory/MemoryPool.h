#pragma once

#include <cstddef>
#include <vector>
#include <mutex>

namespace memory {

class MemoryPool {
public:
    explicit MemoryPool(size_t blockSize, size_t blockCount = 1024);
    ~MemoryPool();
    
    void* allocate();
    void deallocate(void* ptr);
    
    size_t blockSize() const { return blockSize_; }
    size_t blockCount() const { return blocks_.size(); }
    
private:
    struct Block {
        char* data;
        bool used;
    };
    
    size_t blockSize_;
    std::vector<Block> blocks_;
    std::mutex mutex_;
};

} // namespace memory