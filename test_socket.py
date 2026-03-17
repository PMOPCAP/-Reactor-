import socket
import json
import time

sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
sock.settimeout(5)
try:
    sock.connect(("127.0.0.1", 8080))
    print("Connected!")

    # 发送 WebSocket 握手请求
    handshake = "GET / HTTP/1.1\r\nHost: 127.0.0.1:8080\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n"
    sock.send(handshake.encode())
    print("Sent handshake")

    # 接收响应
    try:
        response = sock.recv(4096)
        print("Response:", response.decode())
    except socket.timeout:
        print("Timeout waiting for response")

    sock.close()
except Exception as e:
    print("Error:", e)
