import socket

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
    print(f"Failed test for 1 client: {e}")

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