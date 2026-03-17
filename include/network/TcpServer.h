#pragma once

#include "reactor/Reactor.h"
#include "TcpConnection.h"
#include <unordered_map>
#include <string>
#include <thread>
#include <vector>
#include <mutex>
#include <map>

namespace network {

class TcpServer {
public:
    using ConnectionCallback = std::function<void(const TcpConnectionPtr&)>;
    using MessageCallback = std::function<void(const TcpConnectionPtr&, Buffer*)>;
    using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>;
    using CloseCallback = std::function<void(const TcpConnectionPtr&)>;
    
    TcpServer(reactor::Reactor* reactor, const std::string& ip, uint16_t port);
    ~TcpServer();
    
    void start();
    void stop();
    void broadcast(const std::string& message);
    void broadcastToOthers(const std::string& message, int excludeFd);
    int getOnlineCount() const;
    
    void setConnectionCallback(ConnectionCallback cb) { connectionCallback_ = std::move(cb); }
    void setMessageCallback(MessageCallback cb) { messageCallback_ = std::move(cb); }
    void setWriteCompleteCallback(WriteCompleteCallback cb) { writeCompleteCallback_ = std::move(cb); }
    void setCloseCallback(CloseCallback cb) { closeCallback_ = std::move(cb); }
    
private:
    void newConnection(int sockfd, const sockaddr_in& peerAddr);
    void handleConnection(int sockfd, const sockaddr_in& peerAddr);
    void removeConnection(const TcpConnectionPtr& conn);
    void addConnection(int sockfd, const std::string& username);
    void removeConnectionByFd(int sockfd);
    std::string getUsernameByFd(int sockfd);
    
    reactor::Reactor* reactor_;
    int listenFd_;
    std::string ip_;
    uint16_t port_;
    
    std::unordered_map<std::string, TcpConnectionPtr> connections_;
    std::vector<int> clientSockets_;
    std::map<int, std::string> socketToUsername_;
    std::mutex socketsMutex_;
    
    ConnectionCallback connectionCallback_;
    MessageCallback messageCallback_;
    WriteCompleteCallback writeCompleteCallback_;
    CloseCallback closeCallback_;
    
    std::thread acceptThread_;
};

} // namespace network