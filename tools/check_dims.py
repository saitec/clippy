#!/usr/bin/env python3
"""Mechanical checks for Clippy, from hardware/dims.json. Exit 1 on any failure.

The garment carries nothing. The pod's bayonet cup grips a back plate through
the intact fabric: three lugs on the plate's boss (fabric draped over them) pass
the entry slots, then ride a helical ramp as you twist until the fabric is pinched.
(c) 2026 the Clippy crew. Apache-2.0.
"""
import json
import math
import pathlib
import sys

D = json.loads((pathlib.Path(__file__).resolve().parent.parent / "hardware/dims.json").read_text())
P, BP, F = D["pod"], D["back_plate"], D["fabric"]
BY = P["bayonet"]
fails = 0


def check(ok, msg):
    global fails
    print(("ok   " if ok else "FAIL ") + msg)
    fails += 0 if ok else 1


# ---- pod stack: ordered, no overlaps except the display sitting on component height, fits the shell
stack = P["stack"]
for a, b in zip(stack, stack[1:]):
    if (a["id"], b["id"]) == ("components", "display"):
        continue  # the display's FPC tail sits beside the parts; the 0.1 mm overlap is its foam tape
    check(a["z"][1] <= b["z"][0], f"{a['id']} ends ({a['z'][1]}) before {b['id']} starts ({b['z'][0]})")
check(stack[-1]["z"][1] == P["height"], f"stack top {stack[-1]['z'][1]} == pod height {P['height']}")
inner_d = P["diameter"] - 2 * P["wall"]
for layer in stack:
    d = layer.get("d", layer.get("od"))
    if layer["id"] != "top_cap":
        check(d <= inner_d, f"{layer['id']} Ø{d} fits inside the Ø{inner_d} shell")
check(stack[0]["z"][1] >= BY["cup_ceiling_z"], f"cup layer reaches the {BY['cup_ceiling_z']} mm cup ceiling")
check(2 * BY["undercut_radius"] + 2 * 1.0 <= stack[0]["od"], "undercut leaves a 1 mm cup wall")

# ---- radial: boss + fabric passes the ledge; lug + fabric clears the undercut; lug catches the ledge
tmin, tmax = F["min_thickness"], F["max_thickness"]
check(BP["boss_radius"] + tmax <= BY["ledge_radius"] - 0.2,
      f"boss r{BP['boss_radius']} + thickest fabric {tmax} clears the ledge r{BY['ledge_radius']} by 0.2")
check(BP["lug_outer_radius"] + tmax <= BY["undercut_radius"],
      f"lug r{BP['lug_outer_radius']} + {tmax} fabric fits the undercut r{BY['undercut_radius']}")
engage = BP["lug_outer_radius"] + tmin - BY["ledge_radius"]
check(engage >= 0.8, f"lug overlaps the ledge by {engage:.2f} mm with the thinnest fabric (>= 0.8)")
check(BP["lug_width"] + 2 * tmax <= BY["entry_slot_width"],
      f"lug {BP['lug_width']} + 2 x {tmax} fabric enters the {BY['entry_slot_width']} mm slot")
slot_deg = math.degrees(BY["entry_slot_width"] / BY["ledge_radius"])
check(slot_deg + BY["twist_deg"] <= 120, f"slot {slot_deg:.0f}° + twist {BY['twist_deg']}° fit between 3 lugs (120°)")
lug_deg = math.degrees((BP["lug_width"] + 2 * tmax) / BY["ledge_radius"])
check(BY["lead_in_deg"] >= lug_deg, f"{BY['lead_in_deg']}° lead-in puts the whole lug ({lug_deg:.0f}° with fabric) under the ledge before the ramp")
check(BY["lead_in_deg"] + BY["ramp_deg"] == BY["twist_deg"], "lead-in + ramp = total twist")
check(BP["diameter"] >= P["diameter"], "back plate is at least as wide as the pod, so the pinch load spreads")

# ---- axial: where the ramp stops for each fabric, and that everything fits under the cup ceiling.
# disc top sits at z = -t (fabric under the pod floor). The lug underside, with fabric between it and
# the ramp, meets the ramp at z_r(φ) = start + lift·φ/ramp (φ = turn past the lead-in)  ->  -t + (boss - lug) = z_r + t.
K = BP["boss_height"] - BP["lug_thickness"] - BY["ramp_start_z"]
print("     fabric (compressed)         lock angle")
for name, t in sorted(F["examples"].items(), key=lambda kv: kv[1]):
    ramp = BY["ramp_deg"] * (K - 2 * t) / BY["ramp_lift"]
    theta = BY["lead_in_deg"] + ramp
    check(4.9 <= ramp <= BY["ramp_deg"], f"  {name:<24} {t:4.2f} mm  -> locks at {theta:4.1f}° of turn ({ramp:4.1f}° up the ramp)")
    top = BY["ramp_start_z"] + BY["ramp_lift"] * ramp / BY["ramp_deg"] + t + BP["lug_thickness"] + t
    check(top <= BY["cup_ceiling_z"] - 0.1, f"  {name:<24} lug + fabric top {top:.2f} under the {BY['cup_ceiling_z']} ceiling")

# ---- Hall sensor: field from the plate magnet at the PCB underside (on-axis cylinder magnet)
M = BP["magnet"]
Br, R, L = 1.45, M["d"] / 2, M["t"]
pcb_bottom = next(s for s in stack if s["id"] == "pcb")["z"][0]
for t in (tmin, tmax):
    magnet_top = -t + BP["boss_height"]
    z = pcb_bottom - magnet_top
    B = Br / 2 * ((L + z) / math.hypot(R, L + z) - z / math.hypot(R, z)) * 1000
    check(B >= 5 * P["hall"]["threshold_mT"],
          f"Hall sees {B:.0f} mT at {z:.2f} mm with {t} mm fabric (>= 5 x the {P['hall']['threshold_mT']} mT threshold)")
far = 15.0
B = Br / 2 * ((L + far) / math.hypot(R, L + far) - far / math.hypot(R, far)) * 1000
check(B < P["hall"]["threshold_mT"], f"and only {B:.2f} mT once the pod is {far:.0f} mm away (reads undocked)")

print(f"\n{'all checks pass' if not fails else str(fails) + ' check(s) failed'}")
sys.exit(1 if fails else 0)
