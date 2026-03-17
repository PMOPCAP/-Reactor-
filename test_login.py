import socket
import json

sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.settimeout(5)
sock.connect(("127.0.0.1", 8080))
print("Connected!")

# 发送 WebSocket 握手请求
handshake = "GET / HTTP/1.1\r\nHost: 127.0.0.1:8080\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n"
sock.send(handshake.encode())

# 接收响应
response = sock.recv(4096)
print("Handshake Response:", response.decode()[:200])

# 发送登录消息 (WebSocket 帧格式)
msg = json.dumps({"type": "login", "username": "test", "password": "123"})
# 简单文本帧: 0x81 + 长度 + 数据
frame = bytes([0x81]) + bytes([len(msg)]) + msg.encode()
sock.send(frame)
print("Sent login message, frame:", frame)

# 接收响应 (可能多次 recv)
sock.settimeout(3)
all_data = b""
try:
    while True:
        data = sock.recv(4096)
        if not data:
            break
        all_data += data
        print("Received:", data)
except socket.timeout:
    pass

print("All data:", all_data)
sock.close()
