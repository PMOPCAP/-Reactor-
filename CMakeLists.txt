cmake_minimum_required(VERSION 3.14)
project(reactor_chat_system)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(MSVC)
    add_compile_options(/W4 /WX)
else()
    add_compile_options(-Wall -Wextra -Werror)
endif()

include_directories(include)

# 核心库
add_library(reactor_core
    src/reactor/Reactor.cpp
    src/reactor/EventLoop.cpp
    src/reactor/Channel.cpp
    src/reactor/ThreadPool.cpp
)

# 网络库
add_library(network
    src/network/TcpServer.cpp
    src/network/TcpConnection.cpp
    src/network/Buffer.cpp
)

# 内存池
add_library(memory
    src/memory/MemoryPool.cpp
    src/memory/ObjectPool.cpp
)

# 无锁队列
add_library(lockfree
    src/lockfree/Queue.cpp
)

# 分布式组件
add_library(distributed
    src/distributed/ConsistentHash.cpp
    src/distributed/GrpcClient.cpp
    src/distributed/GrpcServer.cpp
)

# 文件传输
add_library(file_transfer
    src/file_transfer/FileProtocol.cpp
    src/file_transfer/FileSender.cpp
    src/file_transfer/FileReceiver.cpp
)

# 存储组件
add_library(storage
    src/storage/RedisClient.cpp
    src/storage/MysqlClient.cpp
)

# 主服务器
add_executable(chat_server
    src/main.cpp
)

# 客户端
add_executable(chat_client
    src/client/Client.cpp
)

# 测试
# enable_testing()
# add_executable(unit_tests
#     tests/ReactorTest.cpp
#     tests/NetworkTest.cpp
#     tests/MemoryTest.cpp
#     tests/LockFreeTest.cpp
#     tests/DistributedTest.cpp
# )

# 链接依赖
target_link_libraries(network PRIVATE reactor_core memory)
target_link_libraries(distributed PRIVATE network)
target_link_libraries(file_transfer PRIVATE network memory)
target_link_libraries(chat_server PRIVATE network distributed file_transfer storage)
target_link_libraries(chat_client PRIVATE network)
# target_link_libraries(unit_tests PRIVATE reactor_core network memory lockfree distributed)

# 在 Windows 下链接 Winsock 库
if(WIN32)
    target_link_libraries(network PRIVATE ws2_32)
    target_link_libraries(chat_server PRIVATE ws2_32)
    target_link_libraries(chat_client PRIVATE ws2_32)
endif()

# 安装配置
install(TARGETS chat_server chat_client
    RUNTIME DESTINATION bin
)

install(TARGETS reactor_core network memory lockfree distributed file_transfer storage
    LIBRARY DESTINATION lib
    ARCHIVE DESTINATION lib
)

install(DIRECTORY include/
    DESTINATION include/reactor_chat
)