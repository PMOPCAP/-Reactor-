#pragma once

#include <string>
#include <memory>
#include <functional>

namespace distributed {

class GrpcServer {
public:
    using MessageHandler = std::function<std::string(const std::string&)>;
    
    GrpcServer(const std::string& serverAddress);
    ~GrpcServer();
    
    void start();
    void stop();
    
    void setMessageHandler(MessageHandler handler) { messageHandler_ = std::move(handler); }
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
    MessageHandler messageHandler_;
};

} // namespace distributed