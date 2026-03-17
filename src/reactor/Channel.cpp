#include "reactor/Channel.h"
#include "reactor/EventLoop.h"
#include <iostream>

namespace reactor {

Channel::Channel(EventLoop* loop, int fd)
    : loop_(loop),
      fd_(fd),
      events_(kNoneEvent),
      revents_(kNoneEvent),
      index_(-1),
      logHup_(true),
      eventHandling_(false) {
}

Channel::~Channel() {
}

void Channel::handleEvent() {
    eventHandling_ = true;
    
    if (revents_ & kReadEvent) {
        if (readCallback_) {
            readCallback_();
        }
    }
    
    if (revents_ & kWriteEvent) {
        if (writeCallback_) {
            writeCallback_();
        }
    }
    
    eventHandling_ = false;
}

void Channel::update() {
    loop_->updateChannel(this);
}

void Channel::remove() {
    loop_->removeChannel(this);
}

} // namespace reactor