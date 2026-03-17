#include "reactor/Reactor.h"
#include "reactor/EventLoop.h"
#include <iostream>
#include <thread>
#include <chrono>
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
#endif

namespace reactor {

Reactor::Reactor(size_t threadCount)
    : mainLoop_(),
      threadPool_(threadCount),
      nextLoopIndex_(0) {
}

Reactor::~Reactor() {
    stop();
}

void Reactor::start() {
    threadPool_.start();
    // 启动主事件循环
    mainLoop_.loop();
}

void Reactor::stop() {
    threadPool_.stop();
}

EventLoop* Reactor::getNextLoop() {
    // 简单的轮询策略
    size_t index = nextLoopIndex_++ % (loops_.size() + 1);
    if (index == 0) {
        return &mainLoop_;
    } else {
        return loops_[index - 1];
    }
}



} // namespace reactor