#include "reactor/EventLoop.h"
#include "reactor/Channel.h"
#include <iostream>
#include <thread>
#include <vector>
#include <algorithm>
#include <chrono>

namespace reactor {

EventLoop::EventLoop()
    : looping_(false),
      quit_(false),
      eventHandling_(false),
      threadId_(std::this_thread::get_id()) {
}

EventLoop::~EventLoop() {
    if (looping_) {
        quit();
    }
}

void EventLoop::loop() {
    looping_ = true;
    quit_ = false;
    
    std::cout << "EventLoop started" << std::endl;
    
    while (!quit_) {
        activeChannels_.clear();
        
        if (!channels_.empty()) {
            for (Channel* ch : channels_) {
                if (ch->isReading()) {
                    activeChannels_.push_back(ch);
                }
            }
            
            if (activeChannels_.empty()) {
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        } else {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        
        eventHandling_ = true;
        for (auto channel : activeChannels_) {
            channel->handleEvent();
        }
        eventHandling_ = false;
        
        doPendingFunctors();
    }
    
    std::cout << "EventLoop stopped" << std::endl;
    looping_ = false;
}

void EventLoop::quit() {
    quit_ = true;
}

void EventLoop::runInLoop(EventCallback cb) {
    if (isInLoopThread()) {
        cb(0);
    } else {
        queueInLoop(std::move(cb));
    }
}

void EventLoop::queueInLoop(EventCallback cb) {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        pendingFunctors_.push_back(std::move(cb));
    }
}

bool EventLoop::isInLoopThread() const {
    return threadId_ == std::this_thread::get_id();
}

void EventLoop::updateChannel(Channel* channel) {
    bool found = false;
    for (Channel* ch : channels_) {
        if (ch == channel) {
            found = true;
            break;
        }
    }
    if (!found) {
        channels_.push_back(channel);
    }
}

void EventLoop::removeChannel(Channel* channel) {
    channels_.erase(std::remove(channels_.begin(), channels_.end(), channel), channels_.end());
}

void EventLoop::doPendingFunctors() {
    std::vector<EventCallback> functors;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        functors.swap(pendingFunctors_);
    }
    
    for (const auto& func : functors) {
        func(0);
    }
}

} // namespace reactor
