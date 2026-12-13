#!/usr/bin/env python3
"""Clippy BOM roll-up.

Reads hardware/bom.csv, rolls up each SKU (pod-face inherits pod-lite; every pod includes one back plate), adds
yield/contingency and certification amortisation, and writes
web/data/bom.json for the site. Run: python3 tools/bom.py
"""
import csv
import json
import pathlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
YIELD_CONTINGENCY = 0.10        # 10% on parts + ops for scrap, MOQ waste and FX
CERT_USD = 60000.0              # FCC + CE/RED + BIS (India) + WPC, once
CERT_UNITS = 100000             # amortised over the first 100k pods
CERT_SKUS = {"pod-lite", "pod-face", "pod-ink"}  # intentional radiators; NFC-only pods and the plate need none


def load():
    rows = []
    with open(ROOT / "hardware" / "bom.csv", newline="") as f:
        for r in csv.DictReader(f):
            r["qty"] = float(r["qty"])
            r["unit_usd_10k"] = float(r["unit_usd_10k"])
            r["line_usd"] = round(r["qty"] * r["unit_usd_10k"], 4)
            rows.append(r)
    return rows


def total(by, sku):
    """Parts + ops for a SKU, following inherit lines all the way down."""
    return sum(total(by, l["part"]) * l["qty"] if l["group"] == "inherit" else l["line_usd"] for l in by[sku])


def rollup(rows):
    by = {}
    for r in rows:
        by.setdefault(r["sku"], []).append(r)
    out = {}
    for sku, lines in by.items():
        own = [l for l in lines if l["group"] != "inherit"]
        out[sku] = {"lines": own, "parts_ops": round(total(by, sku), 2)}
    for sku, d in out.items():
        cont = d["parts_ops"] * YIELD_CONTINGENCY
        cert = CERT_USD / CERT_UNITS if sku in CERT_SKUS else 0.0
        d["contingency"] = round(cont, 2)
        d["cert_amortised"] = round(cert, 2)
        d["landed_usd"] = round(d["parts_ops"] + cont + cert, 2)
    return out


def main():
    data = rollup(load())
    groups = {}
    for sku, d in data.items():
        groups.setdefault(sku, {})
        for l in d["lines"]:
            groups[sku].setdefault(l["group"], 0.0)
            groups[sku][l["group"]] += l["line_usd"]
        for l in (x for x in load() if x["sku"] == sku and x["group"] == "inherit" and x["part"] == "back-plate"):
            groups[sku]["back plate"] = data["back-plate"]["parts_ops"]
    summary = {
        sku: {
            "landed_usd": d["landed_usd"],
            "parts_ops": d["parts_ops"],
            "contingency": d["contingency"],
            "cert_amortised": d["cert_amortised"],
            "by_group": {k: round(v, 2) for k, v in sorted(groups[sku].items(), key=lambda kv: -kv[1])},
            "lines": [{k: l[k] for k in ("group", "part", "spec", "qty", "unit_usd_10k", "line_usd")} for l in d["lines"]],
        }
        for sku, d in data.items()
    }
    summary["_assumptions"] = {
        "volume": "10k units, India/Shenzhen EMS, Dec 2026 distributor pricing",
        "yield_contingency": YIELD_CONTINGENCY,
        "certification_usd": CERT_USD,
        "certification_units": CERT_UNITS,
    }
    out = ROOT / "web" / "data" / "bom.json"
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(json.dumps(summary, indent=1))
    for sku in ("pod-face", "pod-lite", "pod-ink", "pod-tap", "pod-dot", "back-plate"):
        s = summary[sku]
        print(f"{sku:9s} parts+ops ${s['parts_ops']:.2f}  +contingency ${s['contingency']:.2f}  +cert ${s['cert_amortised']:.2f}  = ${s['landed_usd']:.2f}")
    print(f"wrote {out.relative_to(ROOT)}")


if __name__ == "__main__":
    main()
