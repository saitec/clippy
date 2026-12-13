#!/usr/bin/env python3
"""Assemble web/ from the sources: dims, BOM roll-up, landing-mark stats + preview,
and the real code files shown on the page (so the page never drifts from the repo).
Run after any change: python3 tools/build_site.py
(c) 2026 the Clippy crew. Apache-2.0.
"""
import json
import pathlib
import shutil
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
WEB = ROOT / "web"
CODE = {
    "overlay": "firmware/muse-overlay/devices/sdkconfig.clippy-pod",
    "mount": "firmware/components/clippy_mount/mount.c",
    "commands": "firmware/components/clippy_mount/muse_command.c",
    "passport": "firmware/components/clippy_mount/passport.c",
    "app": "firmware/apps/garment.c",
    "guide": "firmware/muse-overlay/devices/guides/clippy.md",
    "mcp": "tools/clippy_mcp.py",
    "tool": "tools/passport.py",
    "checks": "tools/check_dims.py",
    "dst": "embroidery/landing_mark.py",
}


def run(*args):
    subprocess.run([sys.executable, *args], cwd=ROOT, check=True, stdout=subprocess.DEVNULL)


def main():
    run("tools/check_dims.py")
    run("tools/bom.py")
    run("embroidery/landing_mark.py", "--ticks")
    run("tools/passport.py", "selftest")
    run("tools/clippy_mcp.py", "--selftest")
    (WEB / "data").mkdir(parents=True, exist_ok=True)
    shutil.copy(ROOT / "hardware/dims.json", WEB / "data/dims.json")
    shutil.copy(ROOT / "embroidery/out/landing_mark.json", WEB / "data/stitch.json")
    shutil.copy(ROOT / "embroidery/out/landing_mark.svg", WEB / "img/landing-mark.svg")
    checks = subprocess.run([sys.executable, "tools/check_dims.py"], cwd=ROOT, check=True, capture_output=True, text=True).stdout
    (WEB / "data/checks.txt").write_text(checks)
    (WEB / "code").mkdir(exist_ok=True)
    for old in (WEB / "code").glob("*.txt"):
        if old.stem not in CODE:
            old.unlink()
    index = {}
    for key, rel in CODE.items():
        src = ROOT / rel
        dst = WEB / "code" / (key + ".txt")
        dst.write_text(src.read_text())
        index[key] = {"path": rel, "lines": src.read_text().count("\n")}
    (WEB / "data/code.json").write_text(json.dumps(index, indent=1))
    sh = lambda *a: subprocess.run([sys.executable, "tools/passport.py", *a], cwd=ROOT, check=True,
                                   capture_output=True, text=True).stdout.strip()
    wardrobe = []
    for ex in sorted((ROOT / "tools/examples").glob("*.json")):
        qr = sh("qr", str(ex.relative_to(ROOT)))
        wardrobe.append({"file": ex.stem, "qr": qr, "decoded": json.loads(sh("decode", qr))})
    (WEB / "data/passport.json").write_text(json.dumps({"wardrobe": wardrobe}, indent=1))
    print("web/ assembled:", ", ".join(sorted(p.name for p in (WEB / "data").iterdir())))


if __name__ == "__main__":
    main()
