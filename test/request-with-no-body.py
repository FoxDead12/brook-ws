import socket
import random
import string
import sys

host = "localhost"
port = 3001
N = int(sys.argv[1]) if len(sys.argv) > 1 else 5
N_HEADERS = 50
TAMANHO_VALOR = 10

def rand_str(n):
    return "".join(random.choices(string.ascii_letters + string.digits, k=n))

def gerar_pedido(ultimo=False):
    linhas = ["GET / HTTP/1.1", f"Host: {host}"]
    for i in range(N_HEADERS):
        linhas.append(f"X-Header-{i}: {rand_str(TAMANHO_VALOR)}")
    if ultimo:
        linhas.append("Connection: close")
    return "\r\n".join(linhas) + "\r\n\r\n"

pedido = "".join(gerar_pedido(i == N - 1) for i in range(N))
print(f"{N} pedidos, {len(pedido)} bytes")

with socket.create_connection((host, port)) as s:
    s.sendall(pedido.encode())
    resposta = b""
    while True:
        dados = s.recv(4096)
        if not dados:
            break
        resposta += dados
        print(dados.decode(errors="replace"))
