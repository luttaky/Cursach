#!/usr/bin/env python3
"""Быстрая проверка сервера vcalc: аутентификация и три вектора.

Запуск: python3 test_client.py [порт] [логин] [пароль]
Ожидаемые результаты для векторов [1,2,3], [-4,5], [200,200]: 14, 41, 32767.
"""
import hashlib
import socket
import struct
import sys

port = int(sys.argv[1]) if len(sys.argv) > 1 else 33333
login = sys.argv[2] if len(sys.argv) > 2 else "ibst128"
password = sys.argv[3] if len(sys.argv) > 3 else "SupErP@$$w0rd"


def recv_all(s, n):
    data = b""
    while len(data) < n:
        chunk = s.recv(n - len(data))
        if not chunk:
            raise ConnectionError("connection closed")
        data += chunk
    return data


s = socket.create_connection(("127.0.0.1", port))
s.sendall(login.encode())
salt = s.recv(16)
if salt == b"ERR":
    print("login rejected: ERR")
    sys.exit(1)
salt = salt.decode()
s.sendall(hashlib.sha224((salt + password).encode()).hexdigest().upper().encode())
answer = s.recv(16)
print("auth:", answer)
if answer != b"OK":
    sys.exit(1)

vectors = [[1, 2, 3], [-4, 5], [200, 200]]
s.sendall(struct.pack("<I", len(vectors)))
for v in vectors:
    s.sendall(struct.pack("<I", len(v)) + struct.pack("<%dh" % len(v), *v))
    print(v, "->", struct.unpack("<h", recv_all(s, 2))[0])
s.close()
