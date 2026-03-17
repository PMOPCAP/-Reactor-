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
    #ifdef _WIN32
    // 初始化 Winsock
    WSADATA wsaData;
    int result = WSAStartup(MAKEWORD(2, 2), &wsaData);
    if (result != 0) {
        std::cerr << "WSAStartup error: " << result << std::endl;
        return 1;
    }
    std::cout << "WSAStartup successful" << std::endl;
    #endif
    
    // 创建套接字
    int listenFd = socket(AF_INET, SOCK_STREAM, 0);
    if (listenFd < 0) {
        std::cerr << "socket create error" << std::endl;
        #ifdef _WIN32
        WSACleanup();
        #endif
        return 1;
    }
    std::cout << "Socket created successfully, fd: " << listenFd << std::endl;
    
    // 设置地址重用
    int opt = 1;
    result = setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR, (char*)&opt, sizeof(opt));
    if (result < 0) {
        std::cerr << "setsockopt error" << std::endl;
        #ifdef _WIN32
        closesocket(listenFd);
        WSACleanup();
        #else
        close(listenFd);
        #endif
        return 1;
    }
    std::cout << "setsockopt successful" << std::endl;
    
    // 绑定地址
    sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = inet_addr("127.0.0.1");
    addr.sin_port = htons(8080);
    
    result = bind(listenFd, (sockaddr*)&addr, sizeof(addr));
    if (result < 0) {
        std::cerr << "bind error: " << WSAGetLastError() << std::endl;
        #ifdef _WIN32
        closesocket(listenFd);
        WSACleanup();
        #else
        close(listenFd);
        #endif
        return 1;
    }
    std::cout << "Bind successful to 127.0.0.1:8080" << std::endl;
    
    // 开始监听
    result = listen(listenFd, 1024);
    if (result < 0) {
        std::cerr << "listen error: " << WSAGetLastError() << std::endl;
        #ifdef _WIN32
        closesocket(listenFd);
        WSACleanup();
        #else
        close(listenFd);
        #endif
        return 1;
    }
    std::cout << "Listen successful, backlog: 1024" << std::endl;
    
    // 等待连接
    std::cout << "Waiting for connection..." << std::endl;
    
    while (true) {
        sockaddr_in peerAddr;
        socklen_t peerAddrLen = sizeof(peerAddr);
        int connFd = accept(listenFd, (sockaddr*)&peerAddr, &peerAddrLen);
        if (connFd >= 0) {
            std::cout << "New connection accepted, fd: " << connFd << std::endl;
            
            // 接收消息
            char buffer[1024];
            int bytesRead = recv(connFd, buffer, sizeof(buffer), 0);
            if (bytesRead > 0) {
                buffer[bytesRead] = '\0';
                std::cout << "Received message: " << buffer << std::endl;
                
                // 发送响应
                std::string response = "Echo: " + std::string(buffer);
                send(connFd, response.c_str(), response.length(), 0);
                std::cout << "Sent response: " << response << std::endl;
            }
            
            // 关闭连接
            #ifdef _WIN32
            closesocket(connFd);
            #else
            close(connFd);
            #endif
            std::cout << "Connection closed" << std::endl;
        }
    }
    
    // 清理
    #ifdef _WIN32
    closesocket(listenFd);
    WSACleanup();
    #else
    close(listenFd);
    #endif
    
    return 0;
}