import socket

# 创建套接字
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)

# 连接服务器
try:
    s.connect(('127.0.0.1', 8080))
    print('Connected to server successfully!')
    
    # 发送消息
    message = 'Hello, Reactor Chat System!'
    s.send(message.encode('utf-8'))
    print(f'Sent message: {message}')
    
    # 接收响应
    response = s.recv(1024)
    print(f'Received response: {response.decode("utf-8")}')
    
    # 关闭连接
    s.close()
    print('Connection closed')
except Exception as e:
    print(f'Error: {e}')
    s.close()