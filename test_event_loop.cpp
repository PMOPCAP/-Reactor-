#include "reactor/EventLoop.h"
#include <iostream>
#include <thread>
#include <chrono>

int main() {
    std::cout << "Testing EventLoop..." << std::endl;
    
    reactor::EventLoop loop;
    
    // 启动事件循环
    std::thread t([&loop]() {
        std::cout << "EventLoop started" << std::endl;
        loop.loop();
        std::cout << "EventLoop exited" << std::endl;
    });
    
    // 等待3秒
    std::this_thread::sleep_for(std::chrono::seconds(3));
    
    // 停止事件循环
    std::cout << "Stopping EventLoop..." << std::endl;
    loop.quit();
    
    // 等待线程结束
    t.join();
    
    std::cout << "Test completed" << std::endl;
    return 0;
}