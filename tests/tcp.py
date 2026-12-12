import socket
import time

HOST = "127.0.0.1"
PORT = 8080

# 1 client with 1 message

print("Testing 1 client sending 1 message.")

try:
    print("Opening client")

    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    client.connect((HOST, PORT))
    client.sendall(b"Hello, server")
    client.shutdown(socket.SHUT_WR)

    print("Closing client")
    
    client.close()

    print("Test successful")
except Exception as e:
    print(f"Failed test for 1 client sending 1 message: {e}")

# 1 client with multiple messages

print("Testing 1 client sending multiple messages.")

try:
    print("Opening client")

    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    client.connect((HOST, PORT))

    messages = [b"First message\n", b"Second message\n", b"Third message\n"]

    for message in messages:
        client.sendall(message)
        time.sleep(0.2)

    client.shutdown(socket.SHUT_WR)

    print("Closing client")
        
    client.close()

    print("Test successful")
except Exception as e:
    print(f"Failed test for 1 client sending multiple messages: {e}")

# Fragmented message

print("Testing 1 client sending a fragmented message.")

try:
    print("Opening client")

    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    client.connect((HOST, PORT))

    for part in [b"Hello", b" ", b"from", b" ", b"TCP"]:
        client.sendall(part)
        time.sleep(0.3)

    client.shutdown(socket.SHUT_WR)

    print("Closing client")
        
    client.close()

    print("Test successful")
except Exception as e:
    print(f"Failed test for 1 client sending a fragmented message: {e}")

# Large payload

print("Testing 1 client sending a long payload.")

try:
    print("Opening client")

    client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    client.connect((HOST, PORT))

    payload = b"A" * 10000
    client.sendall(payload)
    client.shutdown(socket.SHUT_WR)

    print("Closing client")
        
    client.close()

    print("Test successful")
except Exception as e:
    print(f"Failed test for 1 client sending a long payload: {e}")

# N in {10, 50, 51} simultaneous clients

for N in [10, 50, 51]:
    print(f"Testing {N} simultaneous clients")

    try:
        clients = [None] * N

        print("Opening clients")

        for i in range(N):
            print(f"Opening client {i + 1}")
            clients[i] = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            clients[i].connect((HOST, PORT))

        print("Closing clients")

        for i in range(N):
            print(f"Closing client {i + 1}")
            clients[i].close()

        print("Test successful")
    except Exception as e:
        print(f"Failed test for {N} clients: {e}")