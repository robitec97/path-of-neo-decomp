#!/usr/bin/env python3
"""Catch the first CPU fault in a running xemu (started with `-s`: GDB stub on
tcp:1234, and `-monitor unix:SOCK,server,nowait`) and say where it happened.

  xemu_gdb.py SOCK [--map build/default.xbe.map] [--vectors 0,6,13,14] [--timeout 600]
  xemu_gdb.py SOCK --from-entry ...     (xemu started with -S: arm at the XBE entry)

Sets breakpoints on the kernel's handlers for the listed exception vectors
(read from the IDT), resumes, and when one is hit prints the faulting EIP,
error code, CR2, registers, a heuristic stack backtrace (stack words that
point into code), each code address named through the link map: rebuilt
code in PONCODE as `original address + offset` of its function, original
code by its address. Leaves the VM stopped at the fault (`--resume` to
continue instead).
"""
import argparse
import bisect
import os
import re
import socket
import struct
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from xemu_mon import run as monitor  # noqa: E402

ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
REGS = ["eax", "ecx", "edx", "ebx", "esp", "ebp", "esi", "edi", "eip", "eflags",
        "cs", "ss", "ds", "es", "fs", "gs"]
NAMES = {0: "divide error", 6: "invalid opcode", 13: "general protection", 14: "page fault",
         8: "double fault", 3: "breakpoint (int3)", 1: "debug"}
WITH_ERROR_CODE = {8, 10, 11, 12, 13, 14, 17}
XBE_ENTRY = 0x0017E572


class Gdb:
    def __init__(self, host="127.0.0.1", port=1234):
        for _ in range(100):     # xemu opens the stub a moment after the monitor
            try:
                self.s = socket.create_connection((host, port))
                break
            except ConnectionRefusedError:
                time.sleep(0.1)
        else:
            raise SystemExit("no GDB stub on tcp:1234 (start xemu with -s)")
        self.buf = b""
        self.stops = []

    def _read_packet(self, timeout=None):
        self.s.settimeout(timeout)
        while True:
            m = re.search(rb"\$([^#]*)#([0-9a-fA-F]{2})", self.buf)
            if m:
                self.buf = self.buf[m.end():]
                self.s.sendall(b"+")
                return m.group(1).decode("latin-1")
            chunk = self.s.recv(65536)
            if not chunk:
                raise ConnectionError("GDB stub closed the connection")
            self.buf += chunk

    def send(self, data, timeout=10):
        pkt = data.encode()
        self.s.sendall(b"$" + pkt + b"#" + f"{sum(pkt) & 0xFF:02x}".encode())
        if data == "?":
            return self._read_packet(timeout)
        # A stop (the VM paused by the monitor, or a breakpoint) can be reported while a
        # command waits for its reply: keep it for wait_stop().
        while True:
            reply = self._read_packet(timeout)
            if reply[:1] in ("T", "S") and re.fullmatch(r"[TS][0-9a-fA-F]{2}.*", reply):
                self.stops.append(reply)
                continue
            return reply

    def wait_stop(self, timeout):
        if self.stops:
            return self.stops.pop(0)
        return self._read_packet(timeout)

    def interrupt(self):
        self.s.sendall(b"\x03")
        return self._read_packet(10)

    def regs(self):
        raw = bytes.fromhex(self.send("g")[:len(REGS) * 8])
        return dict(zip(REGS, struct.unpack(f"<{len(REGS)}I", raw)))

    def mem(self, addr, n):
        r = self.send(f"m{addr:x},{n:x}")
        if r.startswith("E"):
            return None
        return bytes.fromhex(r)

    def dword(self, addr):
        b = self.mem(addr, 4)
        return None if b is None else struct.unpack("<I", b)[0]


class CodeMap:
    def __init__(self, path):
        self.rebuilt = []      # (new address, original address, symbol, object)
        if path and os.path.exists(path):
            for line in open(path):
                if line.startswith("#"):
                    continue
                orig, new, _st, sym, obj = line.rstrip("\n").split("\t")
                self.rebuilt.append((int(new, 16), int(orig, 16), sym, obj))
        self.rebuilt.sort()
        self.keys = [r[0] for r in self.rebuilt]
        self.lo = self.keys[0] if self.keys else 0
        self.hi = 0x00676A61 if self.keys else 0

    def name(self, a):
        if self.keys and self.lo <= a:
            i = bisect.bisect_right(self.keys, a) - 1
            if i >= 0 and a - self.keys[i] < 0x10000:
                new, orig, sym, obj = self.rebuilt[i]
                return f"rebuilt 0x{orig:08X}+0x{a - new:X} {sym} ({obj})"
        if 0x00011000 <= a < 0x0017BBAD:
            return "original game code"
        if 0x0017BBAD <= a < 0x0021BD00:
            return "original XAPI/CRT/Havok"
        if 0x0021BD00 <= a < 0x0027E600:
            return "original D3D/XGRAPHICS/DSOUND/XPP"
        if a >= 0x80000000:
            return "kernel"
        return None


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("sock")
    ap.add_argument("--map", default=os.path.join(ROOT, "build", "default.xbe.map"))
    ap.add_argument("--vectors", default="0,6,13,14")
    ap.add_argument("--timeout", type=float, default=600)
    ap.add_argument("--resume", action="store_true")
    ap.add_argument("--from-entry", action="store_true",
                    help="xemu was started frozen (-S): run to the XBE entry point, then arm")
    ap.add_argument("--trace-from", metavar="ADDR",
                    help="when execution first reaches ADDR (an original function address with a rebuilt "
                         "body, or 0x... in PONCODE), start QEMU's per-block execution log (--trace-log)")
    ap.add_argument("--trace-log", default=os.path.expanduser("~/tools/pon-xbox/exec.log"))
    ap.add_argument("--now", action="store_true",
                    help="the VM is already stopped at a fault handler (a catcher died): report it")
    a = ap.parse_args()
    cmap = CodeMap(a.map)

    g = Gdb()
    g.send("?")                  # QEMU stops the VM when a debugger connects
    if a.from_entry:
        # The kernel sets up its IDT before it starts the title.
        g.send(f"Z0,{XBE_ENTRY:x},1")
        g.s.sendall(b"$c#63")
        g._read_packet(a.timeout)
        g.send(f"z0,{XBE_ENTRY:x},1")
        print(f"at the XBE entry point 0x{XBE_ENTRY:08X}", flush=True)
    info = monitor(a.sock, ["info registers"])[0]
    idt = int(re.search(r"IDT=\s*([0-9a-f]+)", info).group(1), 16)
    handlers = {}
    for v in (int(x) for x in a.vectors.split(",")):
        lo, sel, _z, hi = struct.unpack("<HHHH", g.mem(idt + 8 * v, 8))
        handlers[(hi << 16) | lo] = v
        if g.send(f"Z0,{(hi << 16) | lo:x},1") != "OK":
            raise SystemExit(f"could not set a breakpoint on vector {v}")
    print("watching " + ", ".join(f"{NAMES.get(v, v)} @0x{h:08X}" for h, v in handlers.items()), flush=True)

    if a.trace_from:
        t = int(a.trace_from, 16)
        t = next((new for new, orig, _s, _o in cmap.rebuilt if orig == t), t)
        g.send(f"Z0,{t:x},1")
        g.s.sendall(b"$c#63")
        stop = g._read_packet(a.timeout)
        if g.regs()["eip"] != t:
            raise SystemExit(f"stopped before reaching 0x{t:08X}: {stop}")
        g.send(f"z0,{t:x},1")
        if os.path.exists(a.trace_log):
            os.remove(a.trace_log)
        monitor(a.sock, [f'logfile "{a.trace_log}"', "log exec,nochain"])
        print(f"reached 0x{t:08X}; logging executed blocks to {a.trace_log}", flush=True)

    if a.now:
        stop = "(already stopped)"
        if g.regs()["eip"] not in handlers:
            raise SystemExit(f"the VM is not stopped at a fault handler (EIP 0x{g.regs()['eip']:08X})")
        report(a, g, cmap, handlers, stop)
        return
    g.s.sendall(b"$c#63")
    end = time.time() + a.timeout
    try:
        while True:
            stop = g.wait_stop(max(1.0, end - time.time()))
            if g.regs()["eip"] in handlers:
                break
            # A pause from the monitor (xemu_shot.py's stop/cont) is reported here too;
            # the monitor resumes the VM, so just wait for the next stop.
            if time.time() > end:
                raise socket.timeout
    except socket.timeout:
        g.interrupt()
        r = g.regs()
        print(f"no fault within {a.timeout:.0f} s; EIP 0x{r['eip']:08X} {cmap.name(r['eip']) or ''}")
        for h in handlers:
            g.send(f"z0,{h:x},1")
        g.s.sendall(b"$c#63")
        return
    if a.trace_from:
        monitor(a.sock, ["log none"])
    report(a, g, cmap, handlers, stop)


def report(a, g, cmap, handlers, stop):
    r = g.regs()
    v = handlers.get(r["eip"])
    sp = r["esp"]
    err = None
    if v in WITH_ERROR_CODE:
        err, sp = g.dword(sp), sp + 4
    eip, cs, efl = g.dword(sp), g.dword(sp + 4), g.dword(sp + 8)
    cr2 = re.search(r"CR2=([0-9a-f]+)", monitor(a.sock, ["info registers"])[0]).group(1)
    print(f"stop {stop}: {NAMES.get(v, v)} at EIP 0x{eip:08X} ({cmap.name(eip)})"
          + (f", error code 0x{err:X}" if err is not None else "") + f", CR2 0x{cr2}")
    # The handler has not touched the general registers yet: they are the faulting context.
    print("  " + " ".join(f"{k}={r[k]:08X}" for k in REGS[:8]))
    code = g.mem(eip, 16)
    if code:
        print(f"  bytes at EIP: {code.hex(' ')}")
    stack_top = sp + 12      # same privilege level: no ESP/SS pushed
    print("  stack (code addresses only):")
    shown = 0
    for i in range(512):
        w = g.dword(stack_top + 4 * i)
        if w is None:
            break
        n = cmap.name(w)
        if n and n != "kernel":
            print(f"    [esp+0x{4 * i:03X}] 0x{w:08X} {n}")
            shown += 1
            if shown >= 24:
                break
    for h in handlers:
        g.send(f"z0,{h:x},1")
    if a.resume:
        g.s.sendall(b"$c#63")


if __name__ == "__main__":
    main()
