#!/usr/bin/env python3
"""The launcher's side of the port's link option (port2/runtime/link.c): the game talks to this process over a loopback
socket and this process to the relay (port2/link/worker.js) over a secure WebSocket, so the game needs no TLS.  The
messages pass through as they are; the Android launcher has the same in LinkBridge.java.

Standard library only.  `python3 tools/port_link.py CODE NAME [--url URL] [--id ID] [--join] [--port PORT]` runs it alone
(tests): it prints the game's --link argument and stays."""
import base64
import os
import secrets
import socket
import ssl
import struct
import sys
import threading
import time
import urllib.parse

RELAY = os.environ.get("TOMBI_LINK_URL", "")     # wss://link.<the account's subdomain>.workers.dev
PROTOCOL = 1
LETTERS = "ABCDEFGHJKLMNPQRSTUVWXYZ23456789"      # no I, O, 0, 1: read aloud without mistakes
STATUS, OFFLINE, ONLINE, REFUSED = 0x90, 0, 1, 2
MAX = 1 << 16


def new_code():
    return "".join(secrets.choice(LETTERS) for _ in range(6))


def clean_code(text):
    """What the player typed as a room code, "" when it cannot be one."""
    t = "".join(c for c in text.upper() if c.isalnum()).replace("0", "O").replace("1", "I")
    return t if len(t) == 6 and all(c in LETTERS + "IO" for c in t) else ""


class Refused(Exception):
    """The relay's own refusal: noroom, full, version."""


class WebSocket:
    """The little of RFC 6455 this needs: a client, binary messages, pings answered."""

    def __init__(self, url, timeout=8):
        u = urllib.parse.urlsplit(url)
        tls = u.scheme == "wss"
        port = u.port or (443 if tls else 80)
        s = socket.create_connection((u.hostname, port), timeout)
        try:
            s.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
            if tls:
                s = ssl.create_default_context().wrap_socket(s, server_hostname=u.hostname)
            key = base64.b64encode(os.urandom(16)).decode()
            s.sendall(("GET %s?%s HTTP/1.1\r\nHost: %s\r\nUpgrade: websocket\r\nConnection: Upgrade\r\n"
                       "Sec-WebSocket-Key: %s\r\nSec-WebSocket-Version: 13\r\nUser-Agent: tombi-port\r\n\r\n"
                       % (u.path, u.query, u.netloc, key)).encode())
            head = b""
            while b"\r\n\r\n" not in head:
                b = s.recv(1)
                if not b or len(head) > 8192:
                    raise OSError("no answer from the relay")
                head += b
            if b" 101 " not in head.split(b"\r\n", 1)[0]:
                raise OSError("the relay answered " + head.split(b"\r\n", 1)[0].decode("latin-1"))
        except BaseException:
            s.close()
            raise
        s.settimeout(45)            # (a ping goes out every 15 s: silence means a dead connection)
        self.s, self.lock = s, threading.Lock()

    def _frame(self, op, data):
        n, mask = len(data), os.urandom(4)
        head = bytes([0x80 | op]) + (bytes([0x80 | n]) if n < 126 else b"\xfe" + struct.pack(">H", n)) + mask
        k = (mask * (n // 4 + 1))[:n]
        body = (int.from_bytes(data, "big") ^ int.from_bytes(k, "big")).to_bytes(n, "big") if n else b""
        with self.lock:
            self.s.sendall(head + body)

    def send(self, data):
        self._frame(2, data)

    def ping(self):
        self._frame(9, b"")

    def _read(self, n):
        out = b""
        while len(out) < n:
            b = self.s.recv(n - len(out))
            if not b:
                raise OSError("connection closed")
            out += b
        return out

    def recv(self):
        """The next binary message (messages in several frames joined)."""
        whole = b""
        while True:
            a, n = self._read(2)
            n &= 127
            if n == 126:
                n = struct.unpack(">H", self._read(2))[0]
            elif n == 127:
                n = struct.unpack(">Q", self._read(8))[0]
            if n > MAX or len(whole) + n > MAX:
                raise OSError("message too long")
            data, op = self._read(n), a & 15
            if op == 8:
                raise OSError("closed by the relay")
            if op == 9:
                self._frame(10, data)
            elif op in (0, 1, 2):
                whole += data
                if a & 0x80:
                    return whole

    def close(self):
        try:
            self.s.shutdown(socket.SHUT_RDWR)
        except OSError:
            pass
        self.s.close()


class Link:
    """One game's link: connect() first (errors go to the player before the game starts), then the game with arg()."""

    def __init__(self, code, name, player_id, join=False, url=None, log=lambda t: None, port=0):
        q = {"v": PROTOCOL, "id": player_id, "name": name}
        self.base = "%s/r/%s?" % ((url or RELAY).rstrip("/"), code)
        self.code, self.query, self.join, self.log = code, q, join, log
        self.lock = threading.Lock()
        self.ws = self.game = None
        self.early = []                 # messages from before the game connected
        self.done = False
        self.server = socket.create_server(("127.0.0.1", port), backlog=1)
        self.token = secrets.token_hex(8)

    def arg(self):
        return "%d:%s" % (self.server.getsockname()[1], self.token)

    def _open(self, join):
        q = dict(self.query, join=1) if join else self.query
        ws = WebSocket(self.base + urllib.parse.urlencode(q))
        first = ws.recv()
        if first[:1] == b"\x80":
            ws.close()
            raise Refused(first[1:].decode("utf-8", "replace"))
        return ws, first

    def connect(self):
        """Joins the room.  Raises Refused or OSError."""
        self.ws, first = self._open(self.join)
        self.early = [bytes([STATUS, ONLINE]), first]
        threading.Thread(target=self._relay_loop, daemon=True).start()
        threading.Thread(target=self._game_loop, daemon=True).start()
        threading.Thread(target=self._ping_loop, daemon=True).start()

    def _to_game(self, msg):
        with self.lock:
            if self.game is None:
                if msg[0] != 0x83:      # (the others' poses: only the newest ones matter)
                    self.early.append(msg)
                return
            try:
                self.game.sendall(struct.pack("<H", len(msg)) + msg)
            except OSError:
                pass                    # (_game_loop sees the end)

    def _relay_loop(self):
        wait = 1
        while not self.done:
            ws = self.ws
            try:
                while True:
                    self._to_game(ws.recv())
                    wait = 1
            except OSError as e:
                if self.done:
                    return
                self.log("[link] connection lost: %s" % e)
            ws.close()
            self._to_game(bytes([STATUS, OFFLINE]))
            while not self.done:
                time.sleep(wait)
                wait = min(wait * 2, 15)
                if self.done:
                    return
                try:
                    ws, first = self._open(False)
                except Refused as e:
                    self.log("[link] refused: %s" % e)
                    self._to_game(bytes([STATUS, REFUSED]))
                    continue
                except OSError as e:
                    self.log("[link] no connection: %s" % e)
                    continue
                self.log("[link] connected again")
                self._to_game(bytes([STATUS, ONLINE]))
                self._to_game(first)
                self.ws = ws
                if self.done:
                    ws.close()
                break

    def _ping_loop(self):
        while not self.done:
            time.sleep(15)
            try:
                self.ws.ping()
            except OSError:
                pass

    def _game_loop(self):
        try:
            while not self.done:
                g, _ = self.server.accept()
                g.setsockopt(socket.IPPROTO_TCP, socket.TCP_NODELAY, 1)
                g.settimeout(5)
                f = g.makefile("rb")
                try:
                    if f.read(len(self.token)) != self.token.encode():
                        raise OSError("not the game")
                except OSError:
                    g.close()
                    continue
                g.settimeout(None)
                with self.lock:
                    self.game, early, self.early = g, self.early, []
                    for m in early:
                        g.sendall(struct.pack("<H", len(m)) + m)
                while True:
                    h = f.read(2)
                    if len(h) < 2:
                        break
                    n = struct.unpack("<H", h)[0]
                    m = f.read(n)
                    if len(m) < n:
                        break
                    try:
                        self.ws.send(m)
                    except OSError:
                        pass            # (offline: the game sends its changes again after the block)
                break                   # one game per link
        except OSError:
            pass
        self.close()

    def close(self):
        if self.done:
            return
        self.done = True
        for s in (self.game, self.server):
            try:
                if s:
                    s.close()
            except OSError:
                pass
        if self.ws:
            self.ws.close()


def main():
    a = sys.argv[1:]
    opt = {}
    for k in ("--url", "--id", "--port"):
        if k in a:
            i = a.index(k)
            opt[k] = a[i + 1]
            del a[i:i + 2]
    join = "--join" in a
    a = [x for x in a if x != "--join"]
    ln = Link(a[0], a[1], opt.get("--id", a[1]), join, opt.get("--url"), lambda t: print(t, flush=True), int(opt.get("--port", 0)))
    ln.connect()
    print("--link", ln.arg(), flush=True)
    while not ln.done:
        time.sleep(0.2)


if __name__ == "__main__":
    main()
