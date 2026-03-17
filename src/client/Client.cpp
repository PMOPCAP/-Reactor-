#include "network/TcpConnection.h"
#include "network/Buffer.h"
#include <iostream>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
#else
    #include <sys/socket.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif

int main() {
    std::cout << "Starting Chat Client..." << std::endl;
    
    #ifdef _WIN32
    // 初始化 Winsock
    WSADATA wsaData;
    if (WSAStartup(MAKEWORD(2, 2), &wsaData) != 0) {
        std::cerr << "WSAStartup error" << std::endl;
        return 1;
    }
    #endif
    
    // 创建套接字
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        std::cerr << "socket create error" << std::endl;
        #ifdef _WIN32
        WSACleanup();
        #endif
        return 1;
    }
    
    // 连接服务器
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(8080);
    
    if (connect(sockfd, (sockaddr*)&addr, sizeof(addr)) < 0) {
        std::cerr << "connect error" << std::endl;
        #ifdef _WIN32
        closesocket(sockfd);
        WSACleanup();
        #else
        close(sockfd);
        #endif
        return 1;
    }
    
    std::cout << "Connected to server" << std::endl;
    
    // 发送消息
    std::string message;
    while (true) {
        std::cout << "Enter message: ";
        std::getline(std::cin, message);
        
        if (message == "exit") {
            break;
        }
        
        send(sockfd, message.data(), message.size(), 0);
        
        // 接收响应
        char buffer[1024];
        ssize_t n = recv(sockfd, buffer, sizeof(buffer) - 1, 0);
        if (n > 0) {
            buffer[n] = '\0';
            std::cout << "Server response: " << buffer << std::endl;
        }
    }
    
    // 关闭连接
    #ifdef _WIN32
    closesocket(sockfd);
    WSACleanup();
    #else
    close(sockfd);
    #endif
    
    return 0;
}