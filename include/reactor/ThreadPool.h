#pragma once

#include <vector>
#include <thread>
#include <queue>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <atomic>

namespace reactor {

class ThreadPool {
public:
    using Task = std::function<void()>;
    
    explicit ThreadPool(size_t threadCount = 4);
    ~ThreadPool();
    
    void start();
    void stop();
    
    void addTask(Task task);
    
    size_t threadCount() const { return threads_.size(); }
    
private:
    void threadFunc();
    
    std::vector<std::thread> threads_;
    std::queue<Task> tasks_;
    
    std::mutex mutex_;
    std::condition_variable notEmpty_;
    std::condition_variable notFull_;
    
    std::atomic<bool> running_;
    size_t maxQueueSize_;
};

} // namespace reactor