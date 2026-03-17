import asyncio
import websockets
import json

async def test():
    try:
        async with websockets.connect("ws://127.0.0.1:8080") as ws:
            print("Connected!")

            # 发送登录消息
            msg = json.dumps({"type": "login", "username": "test", "password": "123"})
            await ws.send(msg)
            print("Sent:", msg)

            # 接收响应
            result = await ws.recv()
            print("Received:", result)
    except Exception as e:
        print("Error:", e)

asyncio.run(test())
