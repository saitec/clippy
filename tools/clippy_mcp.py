#!/usr/bin/env python3
"""Clippy MCP server: the wardrobe, for any assistant that speaks MCP.

Claude Code, Claude Desktop, ChatGPT (developer mode connectors), Gemini CLI and
anything else with an MCP client can add it. It speaks JSON-RPC 2.0 over stdio,
standard library only, and mirrors the pod's garment.* commands one to one, so
an assistant that learns it here already knows the pod.

  python3 tools/clippy_mcp.py                 # wardrobe in ~/.clippy/wardrobe.json
  python3 tools/clippy_mcp.py --demo          # seeded with tools/examples, in memory
  python3 tools/clippy_mcp.py --selftest      # drives itself through a pipe

  claude mcp add clippy -- python3 /path/to/clippy/tools/clippy_mcp.py --demo

Tools: list_wardrobe, add_garment (from the tag's QR text), wear, get_garment,
care, forget. Passports are checked with the same code as the firmware
(tools/passport.py); brand keys never come here.

(c) 2026 the Clippy crew. Apache-2.0.
"""
import json
import pathlib
import subprocess
import sys

sys.path.insert(0, str(pathlib.Path(__file__).resolve().parent))
import passport  # noqa: E402

ROOT = pathlib.Path(__file__).resolve().parent.parent
PROTOCOL = "2025-06-18"


class Wardrobe:
    def __init__(self, path=None, demo=False):
        self.path = path
        self.items, self.wearing = {}, None
        if demo:
            for f in sorted((ROOT / "tools" / "examples").glob("*.json")):
                raw = passport.encode(json.loads(f.read_text()))
                self.items[raw[104:112].hex()] = raw
            self.wearing = next(iter(self.items), None)
        elif path and path.exists():
            d = json.loads(path.read_text())
            self.items = {u: bytes.fromhex(h) for u, h in d["items"].items()}
            self.wearing = d.get("wearing")

    def save(self):
        if self.path:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            self.path.write_text(json.dumps({"items": {u: r.hex() for u, r in self.items.items()}, "wearing": self.wearing}))

    def card(self, uid):
        d = passport.decode(self.items[uid])
        d["wearing"] = uid == self.wearing
        return d

    def find(self, uid=None, title=None):
        if uid:
            return uid if uid in self.items else None
        hits = [u for u in self.items if title and title.lower() in passport.decode(self.items[u])["title"].lower()]
        return hits[0] if len(hits) == 1 else None


TOOLS = [
    {"name": "list_wardrobe", "description": "Every garment the wearer has added, with uid, title, type and which one they have on.",
     "inputSchema": {"type": "object", "properties": {}}},
    {"name": "get_garment", "description": "The passport of the garment the wearer has on now (or of uid): brand|piece title, type, "
     "fabric_gsm, made_yyww, serial / drop_size (0 = open run), story link, care.",
     "inputSchema": {"type": "object", "properties": {"uid": {"type": "string"}}}},
    {"name": "add_garment", "description": "Adds a garment from the text of the QR on its hang tag or care label (contains CLP2:) and wears it.",
     "inputSchema": {"type": "object", "properties": {"qr": {"type": "string"}}, "required": ["qr"]}},
    {"name": "wear", "description": "Marks which garment the wearer has on. Pass uid, or a title fragment that matches exactly one garment.",
     "inputSchema": {"type": "object", "properties": {"uid": {"type": "string"}, "title": {"type": "string"}}}},
    {"name": "care", "description": "Washing and care instructions for the garment on now (or uid), including taking the pod and plate off.",
     "inputSchema": {"type": "object", "properties": {"uid": {"type": "string"}}}},
    {"name": "forget", "description": "Removes a garment from the wardrobe. Confirm with the wearer first.",
     "inputSchema": {"type": "object", "properties": {"uid": {"type": "string"}}, "required": ["uid"]}},
]


def call(w, name, args):
    if name == "list_wardrobe":
        return [{k: w.card(u)[k] for k in ("uid", "title", "type", "wearing")} for u in w.items]
    if name in ("get_garment", "care"):
        uid = args.get("uid") or w.wearing
        if not uid or uid not in w.items:
            raise ValueError("No garment chosen. Ask what they're wearing, or have them scan the tag.")
        c = w.card(uid)
        return {"title": c["title"], "care": c["care"]} if name == "care" else c
    if name == "add_garment":
        raw = passport.from_qr(args["qr"])
        passport.decode(raw)                      # magic, version, CRC
        uid = raw[104:112].hex()
        w.items[uid], w.wearing = raw, uid
        w.save()
        return w.card(uid)
    if name == "wear":
        uid = w.find(args.get("uid"), args.get("title"))
        if not uid:
            raise ValueError("No single garment matches. Call list_wardrobe and pass a uid.")
        w.wearing = uid
        w.save()
        return w.card(uid)
    if name == "forget":
        if w.items.pop(args["uid"], None) is None:
            raise ValueError("Not in the wardrobe.")
        if w.wearing == args["uid"]:
            w.wearing = None
        w.save()
        return {"forgotten": args["uid"]}
    raise KeyError(name)


def handle(w, msg):
    mid, method, params = msg.get("id"), msg.get("method"), msg.get("params") or {}
    if mid is None:
        return None                                # notifications (initialized, cancelled) need no reply
    if method == "initialize":
        result = {"protocolVersion": params.get("protocolVersion", PROTOCOL),
                  "capabilities": {"tools": {}},
                  "serverInfo": {"name": "clippy", "version": "0.5.0"},
                  "instructions": "Clippy is a pod the wearer twists onto any shirt. These tools are their wardrobe. "
                                  "When they say what they're wearing, match it with list_wardrobe and call wear."}
    elif method == "ping":
        result = {}
    elif method == "tools/list":
        result = {"tools": TOOLS}
    elif method == "tools/call":
        try:
            out = call(w, params["name"], params.get("arguments") or {})
            result = {"content": [{"type": "text", "text": json.dumps(out)}], "structuredContent":
                      out if isinstance(out, dict) else {"garments": out}, "isError": False}
        except KeyError as e:
            return {"jsonrpc": "2.0", "id": mid, "error": {"code": -32602, "message": f"unknown tool {e}"}}
        except Exception as e:  # tool-level failure: the model should see it and recover
            result = {"content": [{"type": "text", "text": str(e)}], "isError": True}
    else:
        return {"jsonrpc": "2.0", "id": mid, "error": {"code": -32601, "message": f"no method {method}"}}
    return {"jsonrpc": "2.0", "id": mid, "result": result}


def serve(w):
    for line in sys.stdin:
        line = line.strip()
        if not line:
            continue
        try:
            reply = handle(w, json.loads(line))
        except json.JSONDecodeError:
            reply = {"jsonrpc": "2.0", "id": None, "error": {"code": -32700, "message": "parse error"}}
        if reply:
            sys.stdout.write(json.dumps(reply) + "\n")
            sys.stdout.flush()


def selftest():
    qr = subprocess.run([sys.executable, str(ROOT / "tools/passport.py"), "qr", str(ROOT / "tools/examples/brc-tee-0142.json")],
                        capture_output=True, text=True, check=True).stdout.strip()
    msgs = [
        {"jsonrpc": "2.0", "id": 1, "method": "initialize", "params": {"protocolVersion": PROTOCOL, "capabilities": {},
                                                                        "clientInfo": {"name": "selftest", "version": "0"}}},
        {"jsonrpc": "2.0", "method": "notifications/initialized"},
        {"jsonrpc": "2.0", "id": 2, "method": "tools/list"},
        {"jsonrpc": "2.0", "id": 3, "method": "tools/call", "params": {"name": "wear", "arguments": {"title": "camo"}}},
        {"jsonrpc": "2.0", "id": 4, "method": "tools/call", "params": {"name": "care", "arguments": {}}},
        {"jsonrpc": "2.0", "id": 5, "method": "tools/call", "params": {"name": "add_garment", "arguments": {"qr": "https://x.test/p#" + qr}}},
        {"jsonrpc": "2.0", "id": 6, "method": "tools/call", "params": {"name": "wear", "arguments": {"title": "nothing like this"}}},
    ]
    p = subprocess.run([sys.executable, __file__, "--demo"], input="\n".join(map(json.dumps, msgs)) + "\n",
                       capture_output=True, text=True, check=True)
    r = {m["id"]: m for m in map(json.loads, p.stdout.splitlines())}
    assert sorted(r) == [1, 2, 3, 4, 5, 6], r.keys()
    assert r[1]["result"]["serverInfo"]["name"] == "clippy"
    assert len(r[2]["result"]["tools"]) == len(TOOLS)
    assert "Tiger Camo" in r[3]["result"]["structuredContent"]["title"]
    assert "plate out" in r[4]["result"]["structuredContent"]["care"]
    assert r[5]["result"]["structuredContent"]["title"] == "Bluorng|Racing Club Tee"
    assert r[6]["result"]["isError"]
    print("clippy mcp selftest ok: initialize, tools/list, wear by title, care, add from QR, error path")


if __name__ == "__main__":
    if "--selftest" in sys.argv:
        selftest()
    else:
        demo = "--demo" in sys.argv
        serve(Wardrobe(None if demo else pathlib.Path.home() / ".clippy" / "wardrobe.json", demo=demo))
