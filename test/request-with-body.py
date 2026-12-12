import socket
import random
import string
import sys

host = "localhost"
port = 3001
N = int(sys.argv[1]) if len(sys.argv) > 1 else 100
TAMANHO_BODY = 1024 * 1024  # 1 MB

def gerar_pedido(ultimo=False):
    body = "".join(random.choices(string.ascii_letters + string.digits, k=TAMANHO_BODY))
    linhas = [
        "POST / HTTP/1.1",
        f"Host: {host}",
        "Content-Type: text/plain",
        f"Content-Length: {len(body)}",
    ]
    if ultimo:
        linhas.append("Connection: close")
    return "\r\n".join(linhas) + "\r\n\r\n" + body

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

print(resposta.decode(errors="replace"))
