#pragma once

#include <functional>
#include <vector>
#include <mutex>
#include <thread>

namespace reactor {

class Channel;

class EventLoop {
public:
    using EventCallback = std::function<void(int)>;
    
    EventLoop();
    ~EventLoop();
    
    void loop();
    void quit();
    
    void runInLoop(EventCallback cb);
    void queueInLoop(EventCallback cb);
    
    bool isInLoopThread() const;
    
    void updateChannel(Channel* channel);
    void removeChannel(Channel* channel);
    
private:
    bool looping_;
    bool quit_;
    bool eventHandling_;
    
    std::thread::id threadId_;
    
    std::vector<Channel*> activeChannels_;
    std::vector<Channel*> channels_;
    std::vector<EventCallback> pendingFunctors_;
    
    mutable std::mutex mutex_;
    
    void doPendingFunctors();
};

} // namespace reactor