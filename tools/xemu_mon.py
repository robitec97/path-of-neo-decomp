#!/usr/bin/env python3
"""Send commands to a running xemu's QEMU monitor (xemu started with
`-monitor unix:SOCK,server,nowait`) and print the replies.

  xemu_mon.py SOCK "info registers" "x /8wx 0x0027E600" ...
"""
import re
import socket
import sys
import time

PROMPT = b"(qemu) "
ESCAPES = re.compile(r"\x1b\[[0-9;]*[A-Za-z]")


def run(sock_path, commands, timeout=10.0):
    """Reply text of each command (terminal escapes and the echoed command removed)."""
    s = socket.socket(socket.AF_UNIX, socket.SOCK_STREAM)
    s.connect(sock_path)
    s.settimeout(0.2)

    def until_prompt():
        out, end = b"", time.time() + timeout
        while time.time() < end and not out.endswith(PROMPT):
            try:
                chunk = s.recv(65536)
            except socket.timeout:
                continue
            if not chunk:
                break
            out += chunk
        return out.decode("latin-1")

    until_prompt()  # banner
    replies = []
    for c in commands:
        s.sendall(c.encode() + b"\n")
        text = ESCAPES.sub("", until_prompt()).replace("\r", "")
        lines = text.split("\n")[1:]           # first line: the echoed command
        replies.append("\n".join(l for l in lines if l != PROMPT.decode().strip() and l != PROMPT.decode()))
    s.close()
    return replies


if __name__ == "__main__":
    for r in run(sys.argv[1], sys.argv[2:]):
        print(r)
