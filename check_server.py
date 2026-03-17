import socket

# 检查服务器是否在监听8080端口
try:
    # 创建套接字
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    # 设置超时
    s.settimeout(2)
    # 尝试连接
    result = s.connect_ex(('127.0.0.1', 8080))
    if result == 0:
        print('Server is listening on port 8080')
    else:
        print('Server is not listening on port 8080')
    # 关闭连接
    s.close()
except Exception as e:
    print(f'Error: {e}')