#!/usr/bin/env python3
"""Optional: a brand's "landing mark" for Clippy, as a Tajima .DST file.

Clippy needs nothing on the shirt. A brand that wants to say "this piece is
Clippy-ready" can stitch a thin ring where the pod sits, with three ticks that
show the twist. It is decoration only: no hole, no conductive thread. The pod
covers the inside of the ring, so the satin frames it when it's on and marks
the spot when it's off. Any commercial machine reads DST (Tajima, Barudan,
Brother, Happy, ZSK, Ricoma).

Stops (colour changes), in sewing order:
  1  ORANGE  edge-walk + zigzag underlay, padding, then a raised satin ring
             just outside the pod (Ø35 to Ø38.4 mm)
  2  WHITE   bean-stitch outline, and three twist ticks (--ticks)

Outputs to embroidery/out/: landing_mark.dst, .svg (thread-accurate preview),
.json (stitches, stops, thread used, run time, cost).

  python3 embroidery/landing_mark.py --ticks
  python3 embroidery/landing_mark.py --check embroidery/out/landing_mark.dst

(c) 2026 the Clippy crew. Apache-2.0.
"""
import argparse
import json
import math
import pathlib

HERE = pathlib.Path(__file__).resolve().parent
DIMS = json.loads((HERE.parent / "hardware" / "dims.json").read_text())
POD = DIMS["pod"]
S = {"embroidery_inner_diameter": POD["diameter"] + 1.0, "embroidery_outer_diameter": POD["diameter"] + 4.4,
     "outline_offset": 0.6, "twist_deg": POD["bayonet"]["twist_deg"]}

UNIT = 0.1                 # DST units are 0.1 mm
MAX_STEP = 121             # largest single stitch/jump in DST units (12.1 mm)
SATIN_SPACING = 0.25       # mm between satin columns at the ring's centre line (dense, raised)
PAD_SPACING = 0.70         # mm, padding satin sewn first under the top satin for the 3D lift
HOOPING_USD = 0.12         # per-piece hooping + trimming labour
RUN_LEN = 2.0              # mm, running/bean stitch length
SPM = 850                  # stitches per minute for the run-time estimate
USD_PER_1K = 0.06          # India contract embroidery band, see hardware/bom.csv

COLOURS = [("Tangerine satin (Madeira Polyneon 1878)", "#ff6a13"),
           ("Optic white (Madeira Polyneon 1801)", "#f4f4f2")]


class Design:
    def __init__(self):
        self.cmds = []          # (kind, x_mm, y_mm, colour_index); kind in stitch/jump/stop
        self.colour = 0
        self.at = (0.0, 0.0)

    def stitch(self, x, y):
        self.cmds.append(("stitch", x, y, self.colour))
        self.at = (x, y)

    def jump(self, x, y):
        self.cmds.append(("jump", x, y, self.colour))
        self.at = (x, y)

    def stop(self):
        self.colour += 1
        self.cmds.append(("stop", *self.at, self.colour))

    def run(self, pts, length=RUN_LEN, bean=False):
        """Running stitch along a polyline, optionally tripled (bean)."""
        x0, y0 = pts[0]
        if math.dist(self.at, (x0, y0)) > 1.0:
            self.jump(x0, y0)
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            seg = math.dist((ax, ay), (bx, by))
            n = max(1, round(seg / length))
            for i in range(1, n + 1):
                px, py = ax + (bx - ax) * i / n, ay + (by - ay) * i / n
                if bean:
                    qx, qy = ax + (bx - ax) * (i - 1) / n, ay + (by - ay) * (i - 1) / n
                    self.stitch(px, py)
                    self.stitch(qx, qy)
                self.stitch(px, py)


def circle(r, n=None, start=0.0, turns=1.0, cx=0.0, cy=0.0):
    n = n or max(24, int(2 * math.pi * r * turns / 1.0))
    return [(cx + r * math.cos(start + 2 * math.pi * turns * i / n),
             cy + r * math.sin(start + 2 * math.pi * turns * i / n)) for i in range(n + 1)]


def build(ticks=True):
    d = Design()
    r_in = S["embroidery_inner_diameter"] / 2
    r_out = S["embroidery_outer_diameter"] / 2
    r_mid = (r_in + r_out) / 2

    # Stop 1: orange. Edge-walk underlay, zigzag, padding, then satin.
    d.run(circle(r_in + 0.35, start=0.3))
    d.run(circle(r_out - 0.35, start=0.6))
    n_zig = int(2 * math.pi * r_mid / 2.2)            # open zigzag underlay, 2.2 mm pitch
    zig = []
    for i in range(n_zig + 1):
        a = 2 * math.pi * i / n_zig
        r = r_in + 0.3 if i % 2 == 0 else r_out - 0.3
        zig.append((r * math.cos(a), r * math.sin(a)))
    d.run(zig, length=3.0)
    n_pad = int(2 * math.pi * r_mid / PAD_SPACING)    # padding satin, slightly narrower, other direction
    for i in range(n_pad + 1):
        a = -2 * math.pi * i / n_pad
        r = r_out - 0.25 if i % 2 == 0 else r_in + 0.25
        d.stitch(r * math.cos(a), r * math.sin(a))
    n_sat = int(2 * math.pi * r_mid / SATIN_SPACING)  # top satin columns (two penetrations each)
    for i in range(n_sat + 1):
        a = 2 * math.pi * i / n_sat
        r = r_out if i % 2 == 0 else r_in
        d.stitch(r * math.cos(a), r * math.sin(a))

    # Stop 2: white bean-stitch outline.
    d.stop()
    d.run(circle(r_out + S["outline_offset"], n=int(2 * math.pi * (r_out + 0.6) / RUN_LEN)), bean=True)

    # Three ticks outside the outline: where the lugs go in, and an arc for the turn.
    if ticks:
        r0 = r_out + S["outline_offset"] + 1.2
        for k in range(3):
            a = math.radians(90 + 120 * k)
            d.run([(r0 * math.cos(a), r0 * math.sin(a)), ((r0 + 2.4) * math.cos(a), (r0 + 2.4) * math.sin(a))],
                  length=1.2, bean=True)
            sweep = math.radians(S["twist_deg"] / 2)
            arc = [((r0 + 1.2) * math.cos(a - sweep * t / 8), (r0 + 1.2) * math.sin(a - sweep * t / 8)) for t in range(9)]
            d.run(arc, length=1.2)
    return d


# ---- DST encoding -----------------------------------------------------------

def _ternary(v):
    """Balanced ternary digits for v in [-121, 121] -> dict {1,3,9,27,81: -1/0/1}."""
    out = {}
    for w in (81, 27, 9, 3, 1):
        if v > w // 2:
            out[w], v = 1, v - w
        elif v < -(w // 2):
            out[w], v = -1, v + w
        else:
            out[w] = 0
    assert v == 0
    return out


def _record(dx, dy, flags=0):
    x, y = _ternary(dx), _ternary(dy)
    b0 = b1 = 0
    b2 = 0x03 | flags
    bits = [  # (byte, bit, axis, weight, sign)
        (0, 7, y, 1, 1), (0, 6, y, 1, -1), (0, 5, y, 9, 1), (0, 4, y, 9, -1),
        (0, 3, x, 9, -1), (0, 2, x, 9, 1), (0, 1, x, 1, -1), (0, 0, x, 1, 1),
        (1, 7, y, 3, 1), (1, 6, y, 3, -1), (1, 5, y, 27, 1), (1, 4, y, 27, -1),
        (1, 3, x, 27, -1), (1, 2, x, 27, 1), (1, 1, x, 3, -1), (1, 0, x, 3, 1),
        (2, 5, y, 81, 1), (2, 4, y, 81, -1), (2, 3, x, 81, -1), (2, 2, x, 81, 1),
    ]
    b = [b0, b1, b2]
    for byte, bit, axis, w, sign in bits:
        if axis[w] == sign:
            b[byte] |= 1 << bit
    return bytes(b)


def encode_dst(d, label="Clippy"):
    recs, px, py = [], 0, 0
    xs, ys = [0], [0]
    n_stitch = n_stops = 0
    for kind, x, y, _ in d.cmds:
        tx, ty = round(x / UNIT), round(y / UNIT)
        if kind == "stop":
            recs.append(bytes([0, 0, 0xC3]))
            n_stops += 1
            continue
        while (tx, ty) != (px, py):                    # split long moves into legal steps
            dx = max(-MAX_STEP, min(MAX_STEP, tx - px))
            dy = max(-MAX_STEP, min(MAX_STEP, ty - py))
            last = (px + dx, py + dy) == (tx, ty)
            jump = kind == "jump" or not last
            recs.append(_record(dx, dy, 0x80 if jump else 0))
            px, py = px + dx, py + dy
            xs.append(px)
            ys.append(py)
            if not jump:
                n_stitch += 1
    recs.append(bytes([0, 0, 0xF3]))
    header = (f"LA:{label:<16}\r" f"ST:{len(recs):7d}\r" f"CO:{n_stops:3d}\r"
              f"+X:{max(xs):5d}\r" f"-X:{-min(xs):5d}\r" f"+Y:{max(ys):5d}\r" f"-Y:{-min(ys):5d}\r"
              f"AX:{'+' if px >= 0 else '-'}{abs(px):5d}\r" f"AY:{'+' if py >= 0 else '-'}{abs(py):5d}\r" "MX:+    0\r" "MY:+    0\r" "PD:******\r").encode("ascii") + b"\x1a"
    header = header.ljust(512, b" ")
    return header + b"".join(recs), n_stitch, n_stops, (min(xs), max(xs), min(ys), max(ys))


def decode_dst(blob):
    """Returns [(kind, x_mm, y_mm)], to prove the file round-trips."""
    weights = [(0, 7, "y", 1), (0, 6, "y", -1), (0, 5, "y", 9), (0, 4, "y", -9),
               (0, 3, "x", -9), (0, 2, "x", 9), (0, 1, "x", -1), (0, 0, "x", 1),
               (1, 7, "y", 3), (1, 6, "y", -3), (1, 5, "y", 27), (1, 4, "y", -27),
               (1, 3, "x", -27), (1, 2, "x", 27), (1, 1, "x", -3), (1, 0, "x", 3),
               (2, 5, "y", 81), (2, 4, "y", -81), (2, 3, "x", -81), (2, 2, "x", 81)]
    out, x, y = [], 0, 0
    for i in range(512, len(blob), 3):
        r = blob[i:i + 3]
        if r[2] == 0xF3:
            break
        if r[2] & 0xC3 == 0xC3 and r[0] == r[1] == 0 and r[2] & 0x40:
            out.append(("stop", x * UNIT, y * UNIT))
            continue
        for byte, bit, axis, w in weights:
            if r[byte] >> bit & 1:
                if axis == "x":
                    x += w
                else:
                    y += w
        out.append(("jump" if r[2] & 0x80 else "stitch", x * UNIT, y * UNIT))
    return out


# ---- preview + stats ----------------------------------------------------------

def svg(d, size=760):
    pad, span = 8, 2 * 26.0                       # 52 mm window around the ring
    cx, cy = 0.0, 0.0
    k = (size - 2 * pad) / span
    tx = lambda x: pad + (x - cx + span / 2) * k
    ty = lambda y: pad + (cy + span / 2 - y) * k
    width = {0: 0.42, 1: 0.32}                     # mm, apparent thread width
    parts = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {size} {size}" width="{size}" height="{size}">',
             f'<rect width="{size}" height="{size}" fill="#1f3fbf"/>',
             '<defs><pattern id="knit" width="6" height="6" patternUnits="userSpaceOnUse">'
             '<path d="M0 3h6M3 0v6" stroke="#2a4bd0" stroke-width="1"/></pattern></defs>',
             f'<rect width="{size}" height="{size}" fill="url(#knit)" opacity=".6"/>']
    prev = None
    for kind, x, y, c in d.cmds:
        if kind == "stitch" and prev:
            col = COLOURS[c][1]
            parts.append(f'<line x1="{tx(prev[0]):.1f}" y1="{ty(prev[1]):.1f}" x2="{tx(x):.1f}" y2="{ty(y):.1f}" '
                         f'stroke="{col}" stroke-width="{width[c] * k:.2f}" stroke-linecap="round" opacity=".92"/>')
        prev = (x, y)
    parts.append("</svg>")
    return "\n".join(parts)


def thread_metres(d):
    total, prev = 0.0, None
    per = [0.0, 0.0]
    for kind, x, y, c in d.cmds:
        if kind == "stitch" and prev:
            seg = math.dist(prev, (x, y)) * 1.35 / 1000   # 35% extra: bobbin pull and take-up
            per[c] += seg
            total += seg
        prev = (x, y)
    return round(total, 2), [round(p, 2) for p in per]


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--ticks", action="store_true", help="add the three twist ticks")
    ap.add_argument("--check", help="decode a .dst and print its bounds")
    a = ap.parse_args()
    out = HERE / "out"
    out.mkdir(exist_ok=True)

    if a.check:
        recs = decode_dst(pathlib.Path(a.check).read_bytes())
        xs = [r[1] for r in recs]
        ys = [r[2] for r in recs]
        print(f"{a.check}: {sum(r[0] == 'stitch' for r in recs)} stitches, {sum(r[0] == 'stop' for r in recs)} stops, "
              f"x {min(xs):.1f}..{max(xs):.1f} mm, y {min(ys):.1f}..{max(ys):.1f} mm")
        return

    d = build(ticks=a.ticks)
    blob, n, stops, (x0, x1, y0, y1) = encode_dst(d)
    (out / "landing_mark.dst").write_bytes(blob)
    (out / "landing_mark.svg").write_text(svg(d))

    # Round-trip proof: every decoded stitch lands within half a DST unit of the design.
    # Zero-length stitches (two points in the same 0.1 mm cell) are dropped by the encoder, so compare
    # against the design's positions with those dropped too.
    want, cell, prev_cell = [], None, (0, 0)
    for k, x, y, _ in d.cmds:
        cell = (round(x / UNIT), round(y / UNIT))
        if k == "stitch" and cell != prev_cell:
            want.append((x, y))
        if k != "stop":
            prev_cell = cell
    got = [(x, y) for k, x, y in decode_dst(blob) if k == "stitch"]
    assert len(want) == len(got), (len(want), len(got))
    worst = max(math.dist(w, g) for w, g in zip(want, got))
    assert worst <= 0.0708, worst

    metres, per = thread_metres(d)
    stats = {
        "stitches": n, "colour_stops": stops, "colours": [c[0] for c in COLOURS[:stops + 1]],
        "size_mm": [round((x1 - x0) * UNIT, 1), round((y1 - y0) * UNIT, 1)],
        "thread_m": metres, "thread_m_by_colour": per[:stops + 1],
        "run_time_s": round(n / SPM * 60 + stops * 8, 0),
        "cost_usd": round(n / 1000 * USD_PER_1K + HOOPING_USD, 3),
        "max_roundtrip_error_mm": round(worst, 3),
        "ticks": a.ticks,
    }
    (out / "landing_mark.json").write_text(json.dumps(stats, indent=2))
    print(json.dumps(stats, indent=2))


if __name__ == "__main__":
    main()
