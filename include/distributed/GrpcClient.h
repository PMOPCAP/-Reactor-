#pragma once

#include <string>
#include <memory>

namespace distributed {

class GrpcClient {
public:
    GrpcClient(const std::string& serverAddress);
    ~GrpcClient();
    
    bool sendMessage(const std::string& message);
    std::string receiveMessage();
    
private:
    class Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace distributed