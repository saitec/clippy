#!/usr/bin/env python3
"""Clippy garment passport: encode, decode, sign, check.

The garment carries no electronics, so the passport rides on paper: a QR on
the hang tag or care label ("CLP2:" + base64url of 128 bytes). The pod keeps
the ones you've scanned in its wardrobe. Byte layout is in
firmware/components/clippy_mount/passport.c; this file mirrors it.

  python3 tools/passport.py encode tools/examples/brc-tee-0142.json         # 256 hex chars
  python3 tools/passport.py qr tools/examples/brc-tee-0142.json --key-env BRAND_KEY
  python3 tools/passport.py decode CLP2:Q0wC...                             # hex, QR text or a .bin
  python3 tools/passport.py verify CLP2:Q0wC... --key-env BRAND_KEY
  python3 tools/passport.py selftest

The auth tag is HMAC-SHA256(brand_key, bytes 0..87 || uid)[:16]. The pod
never holds brand keys: the brand (or Clippy's registry, for small labels)
checks the tag when an assistant asks "is this real?". uid is random per
piece; pass "uid" in the JSON to pin it, otherwise one is generated.

(c) 2026 the Clippy crew. Apache-2.0. Use it, fork it.
"""
import argparse
import base64
import hashlib
import hmac
import json
import os
import struct
import sys
import zlib

SIZE = 128
MAGIC = b"CL"
VERSION = 2
QR_PREFIX = "CLP2:"
TYPES = ["tee", "oversized tee", "hoodie", "sweatshirt", "shirt", "jacket", "garment"]
FLAGS = {"plate_included": 0x01, "limited": 0x04, "collab": 0x08}
CARE = {  # care_code -> instruction, one byte so it survives any language
    0: "Not set",
    1: "Twist the pod off, plate out. Cold wash 30 C inside out, no tumble dry, cool iron.",
    2: "Twist the pod off, plate out. Wash 40 C inside out, low tumble.",
    3: "Twist the pod off, plate out. Hand wash cold, dry flat.",
    4: "Twist the pod off, plate out. Dry clean only.",
}
HEADER = struct.Struct("<2sBBHHIBHHIHB")  # 24 bytes: offsets 0..23
assert HEADER.size == 24


def _fixed(s, n):
    b = s.encode("utf-8")
    if len(b) > n:
        raise ValueError(f"{s!r} is {len(b)} bytes; the field holds {n}")
    return b.ljust(n, b"\0")


def encode(p, key=None):
    flags = 0
    for name, bit in FLAGS.items():
        if p.get(name):
            flags |= bit
    head = HEADER.pack(
        MAGIC, VERSION, flags,
        int(p["brand_id"]), int(p.get("collab_id", 0)), int(p["sku_id"]),
        TYPES.index(p["type"]), int(p["fabric_gsm"]), int(p["made_yyww"]),
        int(p["serial"]), int(p.get("drop_size", 0)), int(p.get("care_code", 0)),
    )
    body = head + _fixed(p["title"], 32) + _fixed(p["story"], 32)
    assert len(body) == 88
    uid = bytes.fromhex(p["uid"]) if p.get("uid") else os.urandom(8)
    if len(uid) != 8:
        raise ValueError("uid is 8 bytes (16 hex characters)")
    tag = auth_tag(key, uid, body) if key is not None else bytes(16)
    raw = body + tag + uid + bytes(8)
    raw += struct.pack("<I", zlib.crc32(raw)) + bytes(4)
    assert len(raw) == SIZE
    return raw


def decode(raw):
    if len(raw) != SIZE:
        raise ValueError(f"need {SIZE} bytes, got {len(raw)}")
    if raw[:2] != MAGIC:
        raise ValueError("no CL magic: not a Clippy passport")
    if struct.unpack_from("<I", raw, 120)[0] != zlib.crc32(raw[:120]):
        raise ValueError("CRC mismatch: corrupted passport")
    (_, ver, flags, brand, collab, sku, gtype, gsm, yyww, serial, drop, care) = HEADER.unpack_from(raw)
    if ver != VERSION:
        raise ValueError(f"passport version {ver} not supported")
    text = lambda o: raw[o:o + 32].split(b"\0", 1)[0].decode("utf-8", "replace")
    out = {
        "title": text(24), "story": text(56), "type": TYPES[min(gtype, 6)],
        "brand_id": brand, "collab_id": collab, "sku_id": sku,
        "fabric_gsm": gsm, "made_yyww": yyww, "serial": serial, "drop_size": drop,
        "care_code": care, "care": CARE.get(care, "Unknown"),
        "auth_tag": raw[88:104].hex(), "uid": raw[104:112].hex(),
    }
    for name, bit in FLAGS.items():
        out[name] = bool(flags & bit)
    return out


def auth_tag(key, uid, body88):
    return hmac.new(key, body88 + bytes(uid), hashlib.sha256).digest()[:16]


def verify(raw, key):
    return hmac.compare_digest(raw[88:104], auth_tag(key, raw[104:112], raw[:88]))


def to_qr(raw):
    return QR_PREFIX + base64.urlsafe_b64encode(raw).decode().rstrip("=")


def from_qr(text):
    i = text.find(QR_PREFIX)
    if i < 0:
        raise ValueError("no CLP2: payload")
    body = text[i + len(QR_PREFIX):].split("&")[0]
    return base64.urlsafe_b64decode(body + "=" * (-len(body) % 4))


def _load(arg):
    if QR_PREFIX in arg:
        return from_qr(arg)
    if os.path.exists(arg):
        data = open(arg, "rb").read()
        try:
            return bytes.fromhex(data.decode().strip())
        except (UnicodeDecodeError, ValueError):
            return data
    return bytes.fromhex(arg)


def selftest():
    p = {
        "title": "Bluorng|Racing Club Tee", "story": "clippy.wear/brc/07-0142", "type": "oversized tee",
        "brand_id": 17, "collab_id": 0, "sku_id": 260712, "fabric_gsm": 280, "made_yyww": 2651,
        "serial": 142, "drop_size": 500, "care_code": 1, "plate_included": True, "limited": True,
        "uid": "2d4f3a1c0b000071",
    }
    key = b"demo-brand-key-not-a-secret"
    raw = encode(p, key)
    d = decode(raw)
    for k, v in p.items():
        assert d[k] == v, (k, d[k], v)
    assert verify(raw, key)
    assert not verify(raw, b"wrong")
    qr = to_qr(raw)
    assert len(qr) == 176 and from_qr("https://clippy.wear/p#" + qr) == raw
    bad = bytearray(raw)
    bad[30] ^= 1
    try:
        decode(bytes(bad))
        raise AssertionError("CRC should have failed")
    except ValueError:
        pass
    print("passport selftest ok:", raw.hex()[:48] + "...")
    return raw


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    sub = ap.add_subparsers(dest="cmd", required=True)
    e = sub.add_parser("encode")
    e.add_argument("json")
    e.add_argument("-o", "--out")
    e.add_argument("--key-env", help="env var holding the brand HMAC key")
    q = sub.add_parser("qr", help="print the hang-tag QR text")
    q.add_argument("json")
    q.add_argument("--key-env")
    d = sub.add_parser("decode")
    d.add_argument("src")
    v = sub.add_parser("verify")
    v.add_argument("src")
    v.add_argument("--key-env", required=True)
    sub.add_parser("selftest")
    a = ap.parse_args()

    if a.cmd == "selftest":
        selftest()
    elif a.cmd in ("encode", "qr"):
        p = json.load(open(a.json))
        key = os.environ[a.key_env].encode() if a.key_env else None
        raw = encode(p, key)
        if a.cmd == "qr":
            print(to_qr(raw))
            return
        if a.out:
            open(a.out, "wb").write(raw)
            print(f"wrote {a.out} ({len(raw)} bytes)")
        else:
            print(raw.hex())
    elif a.cmd == "decode":
        print(json.dumps(decode(_load(a.src)), indent=2))
    elif a.cmd == "verify":
        ok = verify(_load(a.src), os.environ[a.key_env].encode())
        print("authentic" if ok else "NOT authentic")
        sys.exit(0 if ok else 1)


if __name__ == "__main__":
    main()
