#include "memory/MemoryPool.h"
#include <iostream>

namespace memory {

MemoryPool::MemoryPool(size_t blockSize, size_t blockCount)
    : blockSize_(blockSize) {
    blocks_.reserve(blockCount);
    for (size_t i = 0; i < blockCount; ++i) {
        Block block;
        block.data = new char[blockSize];
        block.used = false;
        blocks_.push_back(block);
    }
}

MemoryPool::~MemoryPool() {
    for (auto& block : blocks_) {
        delete[] block.data;
    }
}

void* MemoryPool::allocate() {
    std::lock_guard<std::mutex> lock(mutex_);
    
    for (auto& block : blocks_) {
        if (!block.used) {
            block.used = true;
            return block.data;
        }
    }
    
    // 没有可用块，分配新的
    Block block;
    block.data = new char[blockSize_];
    block.used = true;
    blocks_.push_back(block);
    
    return block.data;
}

void MemoryPool::deallocate(void* ptr) {
    std::lock_guard<std::mutex> lock(mutex_);
    
    for (auto& block : blocks_) {
        if (block.data == ptr) {
            block.used = false;
            return;
        }
    }
    
    // 不在池中，直接释放
    delete[] static_cast<char*>(ptr);
}

} // namespace memory