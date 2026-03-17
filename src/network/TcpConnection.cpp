#include "network/TcpConnection.h"
#include <iostream>
#include <string>
#include <algorithm>
#include <cstring>
#include <cctype>

// 简单的Base64编码实现
static const std::string base64_chars = 
             "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
             "abcdefghijklmnopqrstuvwxyz"
             "0123456789+/";

static inline bool is_base64(unsigned char c) {
    return (isalnum(c) || (c == '+') || (c == '/'));
}

std::string base64_encode(unsigned char const* bytes_to_encode, unsigned int in_len) {
    std::string ret;
    int i = 0;
    int j = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];

    while (in_len--) {
        char_array_3[i++] = *(bytes_to_encode++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = char_array_3[2] & 0x3f;

            for(i = 0; (i <4) ; i++)
                ret += base64_chars[char_array_4[i]];
            i = 0;
        }
    }

    if (i) {
        for(j = i; j < 3; j++)
            char_array_3[j] = '\0';

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        char_array_4[3] = char_array_3[2] & 0x3f;

        for (j = 0; (j < i + 1); j++)
            ret += base64_chars[char_array_4[j]];

        while((i++ < 3))
            ret += '=';
    }

    return ret;
}

// 简单的SHA1实现
#include <cstdint>

// SHA1 实现
void sha1(const unsigned char* data, size_t len, unsigned char* hash) {
    uint32_t h0 = 0x67452301;
    uint32_t h1 = 0xEFCDAB89;
    uint32_t h2 = 0x98BADCFE;
    uint32_t h3 = 0x10325476;
    uint32_t h4 = 0xC3D2E1F0;

    // 填充数据
    size_t newLen = len + 1;
    while (newLen % 64 != 56) newLen++;
    unsigned char* padded = new unsigned char[newLen + 8];
    memcpy(padded, data, len);
    padded[len] = 0x80;
    for (size_t i = len + 1; i < newLen; i++) padded[i] = 0;
    uint64_t bitsLen = static_cast<uint64_t>(len) * 8;
    // 按大端序写入长度（符合 SHA1 标准）
    for (int i = 0; i < 8; ++i) {
        padded[newLen + 7 - i] = static_cast<unsigned char>((bitsLen >> (i * 8)) & 0xFF);
    }

    // 处理每个512位块
    for (size_t i = 0; i < newLen + 8; i += 64) {
        uint32_t w[80];
        for (int j = 0; j < 16; j++) {
            w[j] = (padded[i + j * 4] << 24) | (padded[i + j * 4 + 1] << 16) |
                   (padded[i + j * 4 + 2] << 8) | padded[i + j * 4 + 3];
        }
        for (int j = 16; j < 80; j++) {
            w[j] = (w[j-3] ^ w[j-8] ^ w[j-14] ^ w[j-16]) << 1 | (w[j-3] ^ w[j-8] ^ w[j-14] ^ w[j-16]) >> 31;
        }

        uint32_t a = h0, b = h1, c = h2, d = h3, e = h4;
        for (int j = 0; j < 80; j++) {
            uint32_t f, k;
            if (j < 20) {
                f = (b & c) | ((~b) & d);
                k = 0x5A827999;
            } else if (j < 40) {
                f = b ^ c ^ d;
                k = 0x6ED9EBA1;
            } else if (j < 60) {
                f = (b & c) | (b & d) | (c & d);
                k = 0x8F1BBCDC;
            } else {
                f = b ^ c ^ d;
                k = 0xCA62C1D6;
            }
            uint32_t temp = (a << 5 | a >> 27) + f + e + k + w[j];
            e = d;
            d = c;
            c = b << 30 | b >> 2;
            b = a;
            a = temp;
        }
        h0 += a;
        h1 += b;
        h2 += c;
        h3 += d;
        h4 += e;
    }

    delete[] padded;

    // 按大端序输出 20 字节哈希值
    uint32_t hs[5] = { h0, h1, h2, h3, h4 };
    for (int i = 0; i < 5; ++i) {
        hash[i * 4 + 0] = static_cast<unsigned char>((hs[i] >> 24) & 0xFF);
        hash[i * 4 + 1] = static_cast<unsigned char>((hs[i] >> 16) & 0xFF);
        hash[i * 4 + 2] = static_cast<unsigned char>((hs[i] >> 8) & 0xFF);
        hash[i * 4 + 3] = static_cast<unsigned char>(hs[i] & 0xFF);
    }
}

// 定义SHA_DIGEST_LENGTH
#define SHA_DIGEST_LENGTH 20

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

namespace network {

TcpConnection::TcpConnection(reactor::EventLoop* loop, int sockfd, const sockaddr_in& localAddr, const sockaddr_in& peerAddr)
    : loop_(loop),
      sockfd_(sockfd),
      channel_(loop, sockfd),
      state_(kConnecting),
      localAddr_(localAddr),
      peerAddr_(peerAddr),
      isWebSocket_(false) {
    char buf[64];
    snprintf(buf, sizeof(buf), "%s:%d -> %s:%d", 
             inet_ntoa(localAddr.sin_addr), ntohs(localAddr.sin_port),
             inet_ntoa(peerAddr.sin_addr), ntohs(peerAddr.sin_port));
    name_ = buf;
    
    channel_.setReadCallback([this]() { handleRead(); });
    channel_.setWriteCallback([this]() { handleWrite(); });
    channel_.setCloseCallback([this]() { handleClose(); });
    channel_.setErrorCallback([this]() { handleError(); });
}

TcpConnection::~TcpConnection() {
    #ifdef _WIN32
    closesocket(sockfd_);
    #else
    close(sockfd_);
    #endif
}

void TcpConnection::connectEstablished() {
    setState(kConnected);
    channel_.enableReading();
    if (connectionCallback_) {
        connectionCallback_(shared_from_this());
    }
}

void TcpConnection::connectDestroyed() {
    if (state_ == kConnected) {
        setState(kDisconnected);
        channel_.disableAll();
        if (connectionCallback_) {
            connectionCallback_(shared_from_this());
        }
    }
    channel_.remove();
}

void TcpConnection::send(const void* data, size_t len) {
    if (state_ == kConnected) {
        // 如果没有 EventLoop，直接发送
        if (!loop_) {
            sendInLoop(data, len);
        } else if (loop_->isInLoopThread()) {
            sendInLoop(data, len);
        } else {
            loop_->runInLoop([this, data, len](int) {
                sendInLoop(data, len);
            });
        }
    }
}

void TcpConnection::send(const std::string& message) {
    if (isWebSocket_) {
        // WebSocket消息格式
        std::string wsMessage;
        wsMessage.push_back(0x81); // 文本消息
        
        size_t messageSize = message.size();
        if (messageSize <= 125) {
            wsMessage.push_back(static_cast<char>(messageSize));
        } else if (messageSize <= 65535) {
            wsMessage.push_back(126);
            wsMessage.push_back(static_cast<char>((messageSize >> 8) & 0xFF));
            wsMessage.push_back(static_cast<char>(messageSize & 0xFF));
        } else {
            wsMessage.push_back(127);
            for (int i = 7; i >= 0; --i) {
                wsMessage.push_back(static_cast<char>((messageSize >> (i * 8)) & 0xFF));
            }
        }
        wsMessage += message;
        send(wsMessage.data(), wsMessage.size());
    } else {
        send(message.data(), message.size());
    }
}

void TcpConnection::sendInLoop(const void* data, size_t len) {
    ssize_t nwrote = 0;
    size_t remaining = len;
    bool faultError = false;
    
    if (state_ == kDisconnected) {
        return;
    }
    
    if (!channel_.isWriting() && outputBuffer_.readableBytes() == 0) {
        #ifdef _WIN32
        nwrote = ::send(sockfd_, (const char*)data, len, 0);
        #else
        nwrote = ::write(sockfd_, data, len);
        #endif
        if (nwrote >= 0) {
            remaining = len - nwrote;
            if (remaining == 0 && writeCompleteCallback_) {
                loop_->runInLoop([this](int) {
                    writeCompleteCallback_(shared_from_this());
                });
            }
        } else {
            nwrote = 0;
            #ifdef _WIN32
            int wsaError = WSAGetLastError();
            if (wsaError != WSAEWOULDBLOCK) {
                if (wsaError == WSAECONNABORTED || wsaError == WSAECONNRESET) {
                    faultError = true;
                }
            }
            #else
            if (errno != EWOULDBLOCK) {
                if (errno == EPIPE || errno == ECONNRESET) {
                    faultError = true;
                }
            }
            #endif
        }
    }
    
    if (!faultError && remaining > 0) {
        outputBuffer_.append((const char*)data + nwrote, remaining);
        if (!channel_.isWriting()) {
            channel_.enableWriting();
        }
    }
}

void TcpConnection::shutdown() {
    if (state_ == kConnected) {
        setState(kDisconnecting);
        loop_->runInLoop([this](int) {
            shutdownInLoop();
        });
    }
}

void TcpConnection::shutdownInLoop() {
    if (!channel_.isWriting()) {
        #ifdef _WIN32
        ::shutdown(sockfd_, SD_SEND);
        #else
        ::shutdown(sockfd_, SHUT_WR);
        #endif
    }
}

void TcpConnection::handleRead() {
    int savedErrno = 0;
    ssize_t n = inputBuffer_.readFd(sockfd_, &savedErrno);
    if (n > 0) {
        if (!isWebSocket_) {
            // 检查是否是WebSocket握手
            if (handleWebSocketHandshake()) {
                isWebSocket_ = true;
            } else {
                if (messageCallback_) {
                    messageCallback_(shared_from_this(), &inputBuffer_);
                }
            }
        } else {
            // 处理WebSocket消息
            handleWebSocketMessage();
        }
    } else if (n == 0) {
        handleClose();
    } else {
        #ifdef _WIN32
        WSASetLastError(savedErrno);
        #else
        errno = savedErrno;
        #endif
        handleError();
    }
}

void TcpConnection::handleWrite() {
    if (channel_.isWriting()) {
        #ifdef _WIN32
        ssize_t n = ::send(sockfd_, outputBuffer_.peek(), outputBuffer_.readableBytes(), 0);
        #else
        ssize_t n = ::write(sockfd_, outputBuffer_.peek(), outputBuffer_.readableBytes());
        #endif
        if (n > 0) {
            outputBuffer_.retrieve(n);
            if (outputBuffer_.readableBytes() == 0) {
                channel_.disableWriting();
                if (writeCompleteCallback_) {
                    loop_->runInLoop([this](int) {
                        writeCompleteCallback_(shared_from_this());
                    });
                }
                if (state_ == kDisconnecting) {
                    shutdownInLoop();
                }
            }
        }
    }
}

void TcpConnection::handleClose() {
    setState(kDisconnected);
    channel_.disableAll();
    
    TcpConnectionPtr guardThis(shared_from_this());
    if (connectionCallback_) {
        connectionCallback_(guardThis);
    }
    if (closeCallback_) {
        closeCallback_(guardThis);
    }
}

void TcpConnection::handleError() {
    int err = 0;
    socklen_t len = sizeof(err);
    #ifdef _WIN32
    if (getsockopt(sockfd_, SOL_SOCKET, SO_ERROR, (char*)&err, &len) == 0) {
    #else
    if (getsockopt(sockfd_, SOL_SOCKET, SO_ERROR, &err, &len) == 0) {
    #endif
        std::cerr << "TcpConnection::handleError - SO_ERROR = " << err << std::endl;
    }
}

bool TcpConnection::handleWebSocketHandshake() {
    // 检查是否是HTTP WebSocket握手请求（尽量兼容不同路径/大小写）
    const char* data = inputBuffer_.peek();
    size_t len = inputBuffer_.readableBytes();
    std::string request(data, len);

    // 需要至少读到完整HTTP头（以 \r\n\r\n 结束），否则等待更多数据
    if (request.find("\r\n\r\n") == std::string::npos) {
        return false;
    }

    auto toLower = [](std::string s) {
        std::transform(s.begin(), s.end(), s.begin(), [](unsigned char c) {
            return static_cast<char>(std::tolower(c));
        });
        return s;
    };

    std::string lower = toLower(request);

    const bool looksLikeGet = (lower.rfind("get ", 0) == 0);
    const bool hasUpgrade = (lower.find("\r\nupgrade: websocket") != std::string::npos);
    const bool hasConnUpgrade = (lower.find("\r\nconnection: upgrade") != std::string::npos) ||
                                (lower.find("\r\nconnection: keep-alive, upgrade") != std::string::npos) ||
                                (lower.find("\r\nconnection: upgrade, keep-alive") != std::string::npos);

    if (looksLikeGet && hasUpgrade && hasConnUpgrade) {
        // 提取Sec-WebSocket-Key
        size_t keyPos = lower.find("\r\nsec-websocket-key:");
        if (keyPos != std::string::npos) {
            // keyPos 指向行首的 \r\n，跳过 "\r\nsec-websocket-key:"
            keyPos += 2 + std::string("sec-websocket-key:").size();
            size_t endPos = request.find("\r\n", keyPos);
            if (endPos != std::string::npos) {
                std::string key = request.substr(keyPos, endPos - keyPos);
                // 去除首尾空格
                key.erase(0, key.find_first_not_of(" "));
                key.erase(key.find_last_not_of(" ") + 1);

                // 生成响应
                std::string response = "HTTP/1.1 101 Switching Protocols\r\n";
                response += "Upgrade: websocket\r\n";
                response += "Connection: Upgrade\r\n";
                response += "Sec-WebSocket-Accept: " + generateWebSocketKey(key) + "\r\n";
                response += "\r\n";

                std::cout << "WebSocket handshake success, sending response..." << std::endl;
                // 发送响应
                send(response.data(), response.size());

                // 清空输入缓冲区
                inputBuffer_.retrieveAll();

                // 确保channel启用读事件
                channel_.enableReading();
                return true;
            }
        }
    }
    std::cout << "WebSocket handshake failed, not a valid WS request" << std::endl;
    return false;
}

void TcpConnection::handleWebSocketMessage() {
    while (inputBuffer_.readableBytes() >= 2) {
        const char* data = inputBuffer_.peek();
        // uint8_t fin = (data[0] & 0x80) >> 7; // 暂时未使用
        uint8_t opcode = data[0] & 0x0F;
        uint8_t mask = (data[1] & 0x80) >> 7;
        uint64_t payloadLength = data[1] & 0x7F;
        size_t headerSize = 2;
        
        if (payloadLength == 126) {
            if (inputBuffer_.readableBytes() < 4) return;
            payloadLength = (static_cast<uint16_t>(data[2]) << 8) | static_cast<uint16_t>(data[3]);
            headerSize = 4;
        } else if (payloadLength == 127) {
            if (inputBuffer_.readableBytes() < 10) return;
            payloadLength = 0;
            for (int i = 0; i < 8; ++i) {
                payloadLength = (payloadLength << 8) | static_cast<uint64_t>(data[2 + i]);
            }
            headerSize = 10;
        }
        
        size_t totalSize = headerSize + (mask ? 4 : 0) + payloadLength;
        if (inputBuffer_.readableBytes() < totalSize) return;
        
        // 读取掩码
        uint8_t maskingKey[4] = {0};
        if (mask) {
            memcpy(maskingKey, data + headerSize, 4);
            headerSize += 4;
        }
        
        // 读取并处理负载
        std::string payload(reinterpret_cast<const char*>(data + headerSize), payloadLength);
        if (mask) {
            for (size_t i = 0; i < payloadLength; ++i) {
                payload[i] ^= maskingKey[i % 4];
            }
        }
        
        // 处理消息
        if (opcode == 1) { // 文本消息
            if (messageCallback_) {
                // 创建临时Buffer来传递消息
                Buffer tempBuffer;
                tempBuffer.append(payload.data(), payload.size());
                messageCallback_(shared_from_this(), &tempBuffer);
            }
        } else if (opcode == 9) { // PING -> PONG
            std::string pong;
            pong.push_back(static_cast<char>(0x8A)); // FIN=1, opcode=0xA
            if (payloadLength <= 125) {
                pong.push_back(static_cast<char>(payloadLength));
            } else if (payloadLength <= 65535) {
                pong.push_back(126);
                pong.push_back(static_cast<char>((payloadLength >> 8) & 0xFF));
                pong.push_back(static_cast<char>(payloadLength & 0xFF));
            } else {
                pong.push_back(127);
                for (int i = 7; i >= 0; --i) {
                    pong.push_back(static_cast<char>((payloadLength >> (i * 8)) & 0xFF));
                }
            }
            pong += payload;
            send(pong.data(), pong.size());
        } else if (opcode == 10) { // PONG - ignore
            // no-op
        } else if (opcode == 8) { // 关闭连接
            handleClose();
            return;
        }
        
        inputBuffer_.retrieve(totalSize);
    }
}

std::string TcpConnection::generateWebSocketKey(const std::string& key) {
    std::string combined = key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11";
    
    unsigned char hash[SHA_DIGEST_LENGTH];
    sha1(reinterpret_cast<const unsigned char*>(combined.c_str()), combined.size(), hash);
    
    return base64_encode(hash, SHA_DIGEST_LENGTH);
}

} // namespace network