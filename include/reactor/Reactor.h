#pragma once

#include "EventLoop.h"
#include "ThreadPool.h"

namespace reactor {

class Reactor {
public:
    Reactor(size_t threadCount = 4);
    ~Reactor();
    
    void start();
    void stop();
    
    EventLoop* getNextLoop();
    
    // 暂时注释掉addEvent方法，因为我们现在没有使用它
    // void addEvent(int fd, int events, EventLoop::EventCallback cb);
    
    ThreadPool* getThreadPool() { return &threadPool_; }
    
private:
    EventLoop mainLoop_;
    ThreadPool threadPool_;
    std::vector<EventLoop*> loops_;
    std::atomic<size_t> nextLoopIndex_;
};

} // namespace reactor