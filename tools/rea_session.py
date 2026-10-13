#!/usr/bin/env python3
"""Run a batch of REA MCP tool calls against one live `rea mcp` session.

Each CLI invocation of `rea` re-imports the target into Ghidra. This driver
speaks MCP (newline-delimited JSON-RPC over stdio) to a single `rea mcp`
process, so one Ghidra session serves every call in the batch.

  rea_session.py --list-tools
  rea_session.py CALLS.json [--out results.jsonl]

CALLS.json is a list of {"tool": NAME, "arguments": {...}, "id": "label"}.
Results are written as JSON lines: {"id", "tool", "arguments", "is_error", "result"}.
"""
import argparse
import json
import os
import subprocess
import sys
import threading
import time

DEFAULT_ENV = {
    "GHIDRA_INSTALL_DIR": os.path.expanduser("~/tools/ghidra_12.1.4_PUBLIC"),
    "JAVA_HOME": "/opt/homebrew/opt/openjdk@21",
    "REA_GHIDRA_STARTUP_TIMEOUT_MS": "1800000",
}


class McpClient:
    def __init__(self, cmd=("rea", "mcp")):
        env = dict(os.environ)
        for k, v in DEFAULT_ENV.items():
            env.setdefault(k, v)
        self.proc = subprocess.Popen(cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                                     stderr=subprocess.PIPE, env=env, text=True, bufsize=1)
        self.next_id = 1
        self.stderr_lines = []
        threading.Thread(target=self._drain_stderr, daemon=True).start()

    def _drain_stderr(self):
        for line in self.proc.stderr:
            self.stderr_lines.append(line)

    def _send(self, msg):
        self.proc.stdin.write(json.dumps(msg) + "\n")
        self.proc.stdin.flush()

    def request(self, method, params=None):
        rid = self.next_id
        self.next_id += 1
        self._send({"jsonrpc": "2.0", "id": rid, "method": method, "params": params or {}})
        while True:
            line = self.proc.stdout.readline()
            if not line:
                raise RuntimeError("rea mcp exited:\n" + "".join(self.stderr_lines[-40:]))
            msg = json.loads(line)
            if msg.get("id") == rid and ("result" in msg or "error" in msg):
                if "error" in msg:
                    raise RuntimeError(json.dumps(msg["error"]))
                return msg["result"]
            # Server requests/notifications (progress, logging) are ignored, but
            # requests must be answered so the server does not block.
            if "method" in msg and "id" in msg:
                self._send({"jsonrpc": "2.0", "id": msg["id"], "result": {}})

    def notify(self, method, params=None):
        self._send({"jsonrpc": "2.0", "method": method, "params": params or {}})

    def initialize(self):
        res = self.request("initialize", {
            "protocolVersion": "2025-06-18",
            "capabilities": {},
            "clientInfo": {"name": "matrix-decompile-v2/rea_session", "version": "1"},
        })
        self.notify("notifications/initialized")
        return res

    def list_tools(self):
        tools, cursor = [], None
        while True:
            res = self.request("tools/list", {"cursor": cursor} if cursor else {})
            tools += res.get("tools", [])
            cursor = res.get("nextCursor")
            if not cursor:
                return tools

    def call(self, name, arguments):
        return self.request("tools/call", {"name": name, "arguments": arguments})

    def close(self):
        try:
            self.proc.stdin.close()
            self.proc.wait(timeout=60)
        except Exception:
            self.proc.kill()


def result_payload(res):
    """Prefer structuredContent; fall back to parsed text content."""
    if res.get("structuredContent") is not None:
        return res["structuredContent"]
    texts = [c.get("text", "") for c in res.get("content", []) if c.get("type") == "text"]
    joined = "\n".join(texts)
    try:
        return json.loads(joined)
    except ValueError:
        return joined


def load_names(path):
    names = {}
    for line in open(path):
        if line.strip() and not line.startswith(("#", "address")):
            addr, name = line.rstrip("\n").split("\t")[:2]
            names[f"0x{int(addr, 16):x}"] = name
    return names


def apply_names(client, names, chunk=400):
    """Apply analyst names after open_binary; renames do not survive a session."""
    items, ok, failed = list(names.items()), 0, []
    for i in range(0, len(items), chunk):
        res = result_payload(client.call("set_addresses_names", {"names": dict(items[i:i + chunk])}))
        # normalized_result maps each address to an edit-and-readback success boolean.
        status = res.get("normalized_result", {}) if isinstance(res, dict) else {}
        for addr, name in items[i:i + chunk]:
            if status.get(addr) is True:
                ok += 1
            else:
                failed.append((addr, name, status.get(addr, json.dumps(res)[:200])))
    return ok, failed


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("calls", nargs="?")
    ap.add_argument("--out")
    ap.add_argument("--names", help="names TSV to apply right after open_binary (e.g. config/names.tsv)")
    ap.add_argument("--list-tools", action="store_true")
    args = ap.parse_args()

    client = McpClient()
    try:
        info = client.initialize()
        print(f"connected: {info.get('serverInfo')}", file=sys.stderr)
        if args.list_tools:
            for t in client.list_tools():
                props = t.get("inputSchema", {}).get("properties", {})
                print(f"{t['name']}({', '.join(props)})  — {t.get('description', '').splitlines()[0][:140]}")
            return
        calls = json.load(open(args.calls))
        out = open(args.out, "a") if args.out else sys.stdout
        for c in calls:
            t0 = time.time()
            res = client.call(c["tool"], c.get("arguments", {}))
            rec = dict(id=c.get("id"), tool=c["tool"], arguments=c.get("arguments", {}),
                       is_error=bool(res.get("isError")), seconds=round(time.time() - t0, 1),
                       result=result_payload(res))
            out.write(json.dumps(rec) + "\n")
            out.flush()
            print(f"{c.get('id') or c['tool']}: {'ERROR' if rec['is_error'] else 'ok'} ({rec['seconds']}s)",
                  file=sys.stderr)
            if c["tool"] == "open_binary" and args.names and not rec["is_error"]:
                # Names need a started provider; binary_overview forces the cold start.
                client.call("binary_overview", {})
                ok, failed = apply_names(client, load_names(args.names))
                print(f"names: {ok} applied, {len(failed)} failed", file=sys.stderr)
                out.write(json.dumps(dict(id="apply_names", tool="set_addresses_names", applied=ok,
                                          failed=failed[:200])) + "\n")
    finally:
        client.close()


if __name__ == "__main__":
    main()
