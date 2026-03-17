#include "network/TcpServer.h"
#include "network/TcpConnection.h"
#include <iostream>
#include <fstream>
#include <thread>
#include <vector>
#include <sstream>
#include <iomanip>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>
    #include <wincrypt.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <fcntl.h>
    #include <unistd.h>
#endif

namespace network {

static std::ofstream logFile;

static std::string base64Encode(const unsigned char* data, size_t len) {
    static const char* base64Chars = 
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    
    std::string result;
    for (size_t i = 0; i < len; i += 3) {
        unsigned int triple = (data[i] << 16);
        if (i + 1 < len) triple |= (data[i + 1] << 8);
        if (i + 2 < len) triple |= data[i + 2];
        
        result.push_back(base64Chars[(triple >> 18) & 0x3F]);
        result.push_back(base64Chars[(triple >> 12) & 0x3F]);
        if (i + 1 < len) result.push_back(base64Chars[(triple >> 6) & 0x3F]);
        else result.push_back('=');
        if (i + 2 < len) result.push_back(base64Chars[triple & 0x3F]);
        else result.push_back('=');
    }
    return result;
}

#ifdef _WIN32
static std::string sha1Base64(const std::string& input) {
    HCRYPTPROV hProv = 0;
    HCRYPTHASH hHash = 0;
    BYTE hashData[20];
    DWORD hashLen = 20;
    
    if (!CryptAcquireContext(&hProv, NULL, NULL, PROV_RSA_AES, CRYPT_VERIFYCONTEXT)) {
        return "";
    }
    
    if (!CryptCreateHash(hProv, CALG_SHA1, 0, 0, &hHash)) {
        CryptReleaseContext(hProv, 0);
        return "";
    }
    
    if (!CryptHashData(hHash, (BYTE*)input.c_str(), input.length(), 0)) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }
    
    if (!CryptGetHashParam(hHash, HP_HASHVAL, hashData, &hashLen, 0)) {
        CryptDestroyHash(hHash);
        CryptReleaseContext(hProv, 0);
        return "";
    }
    
    CryptDestroyHash(hHash);
    CryptReleaseContext(hProv, 0);
    
    return base64Encode(hashData, hashLen);
}
#else
#include <openssl/sha.h>
static std::string sha1Base64(const std::string& input) {
    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1((unsigned char*)input.c_str(), input.length(), hash);
    return base64Encode(hash, SHA_DIGEST_LENGTH);
}
#endif

static std::string decode_ws_frame(const std::string& frame) {
    if (frame.size() < 2) return "";
    
    unsigned char second_byte = (unsigned char)frame[1];
    
    bool masked = (second_byte & 0x80) != 0;
    size_t payload_len = second_byte & 0x7F;
    size_t mask_offset = 2;
    
    if (payload_len == 126) {
        if (frame.size() < 4) return "";
        payload_len = ((unsigned char)frame[2] << 8) | (unsigned char)frame[3];
        mask_offset = 4;
    } else if (payload_len == 127) {
        if (frame.size() < 10) return "";
        payload_len = 0;
        for (int i = 0; i < 8; i++) {
            payload_len = (payload_len << 8) | (unsigned char)frame[2 + i];
        }
        mask_offset = 10;
    }
    
    if (frame.size() < mask_offset + (masked ? 4 : 0) + payload_len) {
        return "";
    }
    
    std::string payload;
    if (masked) {
        unsigned char mask[4] = { (unsigned char)frame[mask_offset], (unsigned char)frame[mask_offset+1], 
                                  (unsigned char)frame[mask_offset+2], (unsigned char)frame[mask_offset+3] };
        payload = frame.substr(mask_offset + 4, payload_len);
        for (size_t i = 0; i < payload.size(); i++) {
            payload[i] ^= mask[i % 4];
        }
    } else {
        payload = frame.substr(mask_offset, payload_len);
    }
    return payload;
}

static void send_ws_frame(int sockfd, const std::string& msg) {
    std::string frame;
    frame.push_back((char)0x81);
    if (msg.size() <= 125) {
        frame.push_back((char)msg.size());
    } else {
        frame.push_back((char)126);
        frame.push_back((char)((msg.size() >> 8) & 0xFF));
        frame.push_back((char)(msg.size() & 0xFF));
    }
    frame += msg;
    send(sockfd, frame.c_str(), frame.size(), 0);
}

TcpServer::TcpServer(reactor::Reactor* reactor, const std::string& ip, uint16_t port)
    : reactor_(reactor),
      listenFd_(-1),
      ip_(ip),
      port_(port) {
    
    logFile.open("server_debug.log");
    logFile << "TcpServer starting..." << std::endl;
    
    #ifdef _WIN32
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "WSAStartup error: " << result << std::endl;
        return;
    }
    std::cout << "WSAStartup successful" << std::endl;
    #endif
    
    listenFd_ = socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd_ < 0) {
        std::cerr << "socket create error" << std::endl;
        return;
    }
    std::cout << "Socket created successfully, fd: " << listenFd_ << std::endl;
    
    int opt = 1;
    #ifdef _WIN32
    setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));
    #else
    setsockopt(listenFd_, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    #endif
    
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr(ip.c_str());
    addr.sin_port = htons(port);
    
    int bindResult = bind(listenFd_, (sockaddr*)&addr, sizeof(addr));
    if (bindResult < 0) {
        std::cerr << "bind error: " << bindResult << std::endl;
        return;
    }
    std::cout << "Bind successful to " << ip << ":" << port << std::endl;
    
    int listenResult = listen(listenFd_, 1024);
    if (listenResult < 0) {
        std::cerr << "listen error: " << listenResult << std::endl;
        return;
    }
    std::cout << "Listen successful, backlog: 1024" << std::endl;
}

TcpServer::~TcpServer() {
    #ifdef _WIN32
    closesocket(listenFd_);
    WSACleanup();
    #else
    close(listenFd_);
    #endif
}

void TcpServer::start() {
    std::cout << "TcpServer started on " << ip_ << ":" << port_ << std::endl;
    
    acceptThread_ = std::thread([this]() {
        logFile << "Accept thread started" << std::endl;
        logFile.flush();
        
        while (true) {
            sockaddr_in peerAddr;
            socklen_t peerAddrLen = sizeof(peerAddr);
            logFile << "Calling accept()..." << std::endl;
            logFile.flush();
            
            int connFd = accept(listenFd_, (sockaddr*)&peerAddr, &peerAddrLen);
            logFile << "accept returned, connFd=" << connFd << std::endl;
            logFile.flush();
            
            if (connFd >= 0) {
                logFile << "New connection accepted, fd=" << connFd << std::endl;
                logFile.flush();
                
                std::thread([this, connFd, peerAddr]() {
                    handleConnection(connFd, peerAddr);
                }).detach();
            }
        }
    });
    
    acceptThread_.detach();
}

void TcpServer::handleConnection(int sockfd, const sockaddr_in& peerAddr) {
    logFile << "handleConnection called, fd=" << sockfd << std::endl;
    logFile.flush();
    
    // 先添加到 socket 列表，用户名稍后登录时设置
    {
        std::lock_guard<std::mutex> lock(socketsMutex_);
        clientSockets_.push_back(sockfd);
    }
    
    sockaddr_in localAddr;
    socklen_t len = sizeof(localAddr);
    getsockname(sockfd, (sockaddr*)&localAddr, &len);
    
    std::string connName = ip_ + ":" + std::to_string(port_) + " -> " + 
                          inet_ntoa(peerAddr.sin_addr) + ":" + std::to_string(ntohs(peerAddr.sin_port));
    
    auto conn = std::make_shared<TcpConnection>(nullptr, sockfd, localAddr, peerAddr);
    
    if (connectionCallback_) {
        logFile << "Calling connection callback..." << std::endl;
        logFile.flush();
        connectionCallback_(conn);
    }
    
    char buffer[4096];
    
    while (true) {
        int bytesRead = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
        logFile << "recv returned, bytesRead=" << bytesRead << std::endl;
        logFile.flush();
        
        if (bytesRead <= 0) {
            break;
        }
        
        buffer[bytesRead] = '\0';
        std::string data(buffer, bytesRead);
        logFile << "Received data (" << bytesRead << " bytes): " << data << std::endl;
        logFile.flush();
        
        bool isHandshake = (data.find("Upgrade:") != std::string::npos || 
                           data.find("upgrade:") != std::string::npos);
        
        if (isHandshake) {
            std::string key;
            size_t keyPos = data.find("Sec-WebSocket-Key:");
            if (keyPos != std::string::npos) {
                size_t keyStart = keyPos + 19;
                size_t keyEnd = data.find("\r\n", keyStart);
                key = data.substr(keyStart, keyEnd - keyStart);
                
                while (!key.empty() && (key[0] == ' ' || key[0] == '\t')) {
                    key.erase(key.begin());
                }
                while (!key.empty() && (key.back() == ' ' || key.back() == '\t')) {
                    key.pop_back();
                }
                
                logFile << "WebSocket key: [" << key << "]" << std::endl;
                logFile.flush();
                
                std::string magic = "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
                std::string acceptKey = key + magic;
                std::string acceptValue = sha1Base64(acceptKey);
                
                logFile << "Accept value: " << acceptValue << std::endl;
                logFile.flush();
                
                std::string resp = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + acceptValue + "\r\n\r\n";
                int sent = send(sockfd, resp.c_str(), resp.size(), 0);
                logFile << "Handshake response sent, bytes=" << sent << std::endl;
                logFile.flush();
            } else {
                std::string resp = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: test\r\n\r\n";
                int sent = send(sockfd, resp.c_str(), resp.size(), 0);
                logFile << "Handshake response sent (no key), bytes=" << sent << std::endl;
                logFile.flush();
            }
        } else {
            std::string decoded = decode_ws_frame(data);
            logFile << "Decoded: " << decoded << std::endl;
            logFile.flush();
            
            if (decoded.empty()) {
                logFile << "Empty decoded frame, skipping" << std::endl;
                logFile.flush();
                continue;
            }
            
            if (decoded.find("\"type\":\"login\"") != std::string::npos || 
                decoded.find("\"type\": \"login\"") != std::string::npos ||
                decoded.find("\"type\":\"register\"") != std::string::npos ||
                decoded.find("\"type\": \"register\"") != std::string::npos) {
                
                // 提取用户名
                std::string username;
                size_t userPos = decoded.find("\"username\":");
                if (userPos != std::string::npos) {
                    size_t userStart = decoded.find("\"", userPos + 10);
                    if (userStart != std::string::npos) {
                        size_t userEnd = decoded.find("\"", userStart + 1);
                        if (userEnd != std::string::npos) {
                            username = decoded.substr(userStart + 1, userEnd - userStart - 1);
                        }
                    }
                }
                
                logFile << "Extracted username: [" << username << "]" << std::endl;
                logFile.flush();
                
                // 保存用户名
                {
                    std::lock_guard<std::mutex> lock(socketsMutex_);
                    socketToUsername_[sockfd] = username;
                }
                
                int onlineCount = getOnlineCount();
                
                // 登录响应（包含在线人数）
                std::string resp = "{\"type\":\"loginResult\",\"success\":\"true\",\"onlineCount\":" + std::to_string(onlineCount) + "}";
                send_ws_frame(sockfd, resp);
                
                // 广播用户进入消息
                std::string joinMsg = "{\"type\":\"system\",\"content\":\"" + username + " 进入了聊天室\",\"onlineCount\":" + std::to_string(onlineCount) + "}";
                broadcast(joinMsg);
                
                logFile << "User " << username << " logged in, online: " << onlineCount << std::endl;
                logFile.flush();
                continue;
            }
            
            // 处理消息类型，广播给所有客户端
            if (decoded.find("\"type\":\"message\"") != std::string::npos || 
                decoded.find("\"type\": \"message\"") != std::string::npos) {
                
                logFile << "Broadcasting message to all clients" << std::endl;
                logFile.flush();
                
                // 构建广播消息
                std::string broadcastMsg = decoded;
                
                // 发送给所有客户端（包括发送者）
                broadcast(broadcastMsg);
                continue;
            }
            
            network::Buffer* buf = new network::Buffer();
            buf->append(decoded.data(), decoded.size());
            
            if (messageCallback_) {
                logFile << "Calling message callback..." << std::endl;
                logFile.flush();
                messageCallback_(conn, buf);
            }
            delete buf;
        }
    }
    
    if (closeCallback_) {
        closeCallback_(conn);
    }
    
    // 获取离开的用户名并广播
    std::string leftUsername = getUsernameByFd(sockfd);
    removeConnectionByFd(sockfd);
    
    if (!leftUsername.empty()) {
        int onlineCount = getOnlineCount();
        std::string leaveMsg = "{\"type\":\"system\",\"content\":\"" + leftUsername + " 离开了聊天室\",\"onlineCount\":" + std::to_string(onlineCount) + "}";
        broadcast(leaveMsg);
        logFile << "User " << leftUsername << " left, online: " << onlineCount << std::endl;
        logFile.flush();
    }
    
    #ifdef _WIN32
    closesocket(sockfd);
    #else
    close(sockfd);
    #endif
    
    logFile << "Connection closed: " << connName << std::endl;
    logFile.flush();
}

void TcpServer::stop() {
    std::cout << "TcpServer stopped" << std::endl;
}

void TcpServer::broadcast(const std::string& message) {
    std::lock_guard<std::mutex> lock(socketsMutex_);
    for (int sockfd : clientSockets_) {
        send_ws_frame(sockfd, message);
    }
}

void TcpServer::broadcastToOthers(const std::string& message, int excludeFd) {
    std::lock_guard<std::mutex> lock(socketsMutex_);
    for (int sockfd : clientSockets_) {
        if (sockfd != excludeFd) {
            send_ws_frame(sockfd, message);
        }
    }
}

int TcpServer::getOnlineCount() const {
    return clientSockets_.size();
}

void TcpServer::addConnection(int sockfd, const std::string& username) {
    std::lock_guard<std::mutex> lock(socketsMutex_);
    clientSockets_.push_back(sockfd);
    socketToUsername_[sockfd] = username;
}

std::string TcpServer::getUsernameByFd(int sockfd) {
    std::lock_guard<std::mutex> lock(socketsMutex_);
    auto it = socketToUsername_.find(sockfd);
    if (it != socketToUsername_.end()) {
        return it->second;
    }
    return "";
}

void TcpServer::removeConnectionByFd(int sockfd) {
    std::lock_guard<std::mutex> lock(socketsMutex_);
    for (auto it = clientSockets_.begin(); it != clientSockets_.end(); ++it) {
        if (*it == sockfd) {
            clientSockets_.erase(it);
            break;
        }
    }
    socketToUsername_.erase(sockfd);
}

void TcpServer::newConnection(int, const sockaddr_in&) {
}

void TcpServer::removeConnection(const TcpConnectionPtr& conn) {
    connections_.erase(conn->name());
}

} // namespace network
