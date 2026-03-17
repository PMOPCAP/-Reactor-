#include "reactor/ThreadPool.h"
#include <iostream>

namespace reactor {

ThreadPool::ThreadPool(size_t threadCount)
    : threads_(threadCount),
      running_(false),
      maxQueueSize_(1024) {
}

ThreadPool::~ThreadPool() {
    if (running_) {
        stop();
    }
}

void ThreadPool::start() {
    running_ = true;
    for (size_t i = 0; i < threads_.size(); ++i) {
        threads_[i] = std::thread(&ThreadPool::threadFunc, this);
    }
}

void ThreadPool::stop() {
    running_ = false;
    notEmpty_.notify_all();
    for (auto& thread : threads_) {
        if (thread.joinable()) {
            thread.join();
        }
    }
}

void ThreadPool::addTask(Task task) {
    {
        std::unique_lock<std::mutex> lock(mutex_);
        while (tasks_.size() >= maxQueueSize_ && running_) {
            notFull_.wait(lock);
        }
        if (!running_) {
            return;
        }
        tasks_.push(std::move(task));
    }
    notEmpty_.notify_one();
}

void ThreadPool::threadFunc() {
    while (running_) {
        Task task;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            while (tasks_.empty() && running_) {
                notEmpty_.wait(lock);
            }
            if (!running_) {
                return;
            }
            task = std::move(tasks_.front());
            tasks_.pop();
            notFull_.notify_one();
        }
        task();
    }
}

} // namespace reactor