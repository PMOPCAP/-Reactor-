#pragma once

#include <vector>
#include <mutex>
#include <functional>

namespace memory {

template <typename T>
class ObjectPool {
public:
    using CreateFunc = std::function<T*()>;
    using DestroyFunc = std::function<void(T*)>;
    
    ObjectPool(size_t poolSize = 1024, CreateFunc createFunc = []() { return new T(); }, DestroyFunc destroyFunc = [](T* obj) { delete obj; });
    ~ObjectPool();
    
    T* acquire();
    void release(T* obj);
    
    size_t poolSize() const { return objects_.size(); }
    size_t usedCount() const { return usedCount_; }
    
private:
    std::vector<T*> objects_;
    std::vector<bool> inUse_;
    std::mutex mutex_;
    size_t usedCount_;
    
    CreateFunc createFunc_;
    DestroyFunc destroyFunc_;
};

} // namespace memory