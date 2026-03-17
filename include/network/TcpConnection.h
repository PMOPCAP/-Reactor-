#pragma once

#include "reactor/EventLoop.h"
#include "reactor/Channel.h"
#include "Buffer.h"
#include <memory>
#include <string>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <netinet/in.h>
    #include <sys/socket.h>
    #include <unistd.h>
#endif

namespace network {

class TcpConnection : public std::enable_shared_from_this<TcpConnection> {
public:
    using TcpConnectionPtr = std::shared_ptr<TcpConnection>;
    using ConnectionCallback = std::function<void(const TcpConnectionPtr&)>;
    using MessageCallback = std::function<void(const TcpConnectionPtr&, Buffer*)>;
    using WriteCompleteCallback = std::function<void(const TcpConnectionPtr&)>;
    using CloseCallback = std::function<void(const TcpConnectionPtr&)>;
    
    enum StateE {
        kDisconnected,
        kConnecting,
        kConnected,
        kDisconnecting
    };
    
    TcpConnection(reactor::EventLoop* loop, int sockfd, const sockaddr_in& localAddr, const sockaddr_in& peerAddr);
    ~TcpConnection();
    
    void connectEstablished();
    void connectDestroyed();
    
    void send(const void* data, size_t len);
    void send(const std::string& message);
    void shutdown();
    
    void setConnectionCallback(ConnectionCallback cb) { connectionCallback_ = std::move(cb); }
    void setMessageCallback(MessageCallback cb) { messageCallback_ = std::move(cb); }
    void setWriteCompleteCallback(WriteCompleteCallback cb) { writeCompleteCallback_ = std::move(cb); }
    void setCloseCallback(CloseCallback cb) { closeCallback_ = std::move(cb); }
    
    int fd() const { return sockfd_; }
    const std::string& name() const { return name_; }
    const sockaddr_in& localAddr() const { return localAddr_; }
    const sockaddr_in& peerAddr() const { return peerAddr_; }
    bool connected() const { return state_ == kConnected; }
    
private:
    void sendInLoop(const void* data, size_t len);
    void shutdownInLoop();
    void setState(StateE s) { state_ = s; }
    
    void handleRead();
    void handleWrite();
    void handleClose();
    void handleError();
    
    bool handleWebSocketHandshake();
    void handleWebSocketMessage();
    std::string generateWebSocketKey(const std::string& key);
    
    reactor::EventLoop* loop_;
    const int sockfd_;
    reactor::Channel channel_;
    StateE state_;
    
    Buffer inputBuffer_;
    Buffer outputBuffer_;
    
    std::string name_;
    sockaddr_in localAddr_;
    sockaddr_in peerAddr_;
    
    ConnectionCallback connectionCallback_;
    MessageCallback messageCallback_;
    WriteCompleteCallback writeCompleteCallback_;
    CloseCallback closeCallback_;
    
    bool isWebSocket_ = false;
};

using TcpConnectionPtr = std::shared_ptr<TcpConnection>;

} // namespace network