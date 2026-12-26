# Clippy

![Clippy page: the twist dial, the five-pod lineup and the NFC e-ink tap](media/clippy-demo.gif)

**Hosted version:** https://saitec.github.io/clippy/


**Twist it onto any shirt.** A 34 mm voice pod that locks onto clothes people
already own. The shirt gets nothing: a soft back plate goes inside, the pod
presses on from outside through the fabric and turns to lock, like a camera lens.
The pod runs Meta's open-source
[Muse gadget SDK](https://github.com/facebookincubator/muse-gadget-sdk) on an
ESP32-S3. Its wardrobe and garment passports are plain JSON, so any assistant can
use them: Muse on the pod, anything with MCP (Claude Code, ChatGPT, Gemini…),
and any gadget that can read a QR code.

| | Landed cost (10k units) |
|---|---|
| Pod LITE (light ring + voice), one back plate included | **$8.72** |
| Pod FACE (1.07" round AMOLED), one back plate included | **$13.61** |
| Pod INK (1.02" e-paper, BLE, coin cell; your phone's assistant writes the face) | **$3.67** |
| Pod TAP (1.02" e-paper, no battery: an NFC tap from the phone powers each refresh) | **$2.63** |
| Pod DOT (no screen, an NTAG213 tag that opens the wardrobe link) | **$0.59** |
| Extra back plate, per shirt | **$0.20** |

All five use the same shell, bayonet cup and back plate. INK, TAP and DOT don't run
Muse on the pod; the phone (or any assistant on it) does the talking.

Open `web/index.html` for the presentation: 13 scroll-snap scenes (lookbook, the twist,
exploded views and macros, the Three.js lab, the wardrobe, assistants, the five-pod
lineup, the NFC e-ink tap, brands, code and the plan). Its look is
inspired by Teenage Engineering: grey hardware palette, mono labels, one orange. Concept images are in
`renders/` (Gemini Nano Banana, Meta AI, Sloosh).

## How it works

1. **Plate inside.** Ø36 mm glass-filled nylon disc with a TPU face, a Ø20 mm boss,
   three lugs and one N52 magnet. No electronics.
2. **Press on.** The pod's three slots go over the lugs, fabric and all.
3. **Twist.** 25° slides the lugs under the cup's ledge, then a 40° helical ramp lifts
   them until the fabric is pinched. Silk locks at 64°, fleece at 30°; one cup fits
   0.15 to 1.0 mm of fabric. A Hall switch sees the magnet and the pod buzzes.
4. **Talk.** The pod can't feel which shirt it's on, so it keeps a wardrobe. Each
   garment's passport is a QR on the hang tag (`CLP2:` + 128 bytes). Scan it once,
   then say "I'm in the camo hoodie".

## What's in here

```
hardware/dims.json              every millimetre: pod stack, bayonet, back plate, fabric range
hardware/bom.csv                priced BOM: pod-lite, pod-face, back-plate
hardware/PINOUT.md              ESP32-S3 pins
tools/check_dims.py             proves the twist-lock for every fabric, and the Hall field
tools/bom.py                    BOM roll-up with contingency and certification
tools/passport.py               encode / decode / sign / verify passports, print the tag QR
tools/clippy_mcp.py             MCP server: the wardrobe for any MCP assistant
tools/examples/                 six sample garments
tools/build_site.py             rebuilds web/ data from the sources
schema/                         JSON Schema for a decoded passport
embroidery/landing_mark.py      optional: a brand's stitched ring showing where the pod goes
firmware/components/clippy_mount/   ESP-IDF component: Hall lock, touch ring, haptics, wardrobe, garment.* commands
firmware/muse-overlay/          board overlays + the device guide Muse reads
firmware/apps/garment.c         WASM app for the FACE pod
firmware/tests/                 host test: C codec == Python codec, QR included
firmware/INTEGRATION.md         how it drops into the Muse SDK (two small edits)
renders/                        8 Nano Banana 3 concept renders, full size (old socket-era ones archived)
web/                            the presentation site
docs/ASSISTANTS.md              how Muse, MCP assistants and other gadgets hop on
docs/RESEARCH_PLAN.md           12-month plan, questions, budget
docs/PARTNER_KIT.md             for brands
docs/RESEARCH.md                market and prior-art notes
```

## Try it

```bash
python3 tools/check_dims.py
python3 tools/passport.py selftest
python3 tools/passport.py qr tools/examples/camo-hoodie.json
python3 tools/clippy_mcp.py --selftest
make -C firmware/tests test
python3 embroidery/landing_mark.py --ticks
python3 tools/build_site.py
python3 -m http.server 8765 --directory web
```

Hook it to Claude Code with six sample garments:

```bash
claude mcp add clippy -- python3 tools/clippy_mcp.py --demo
```

## Status, honestly

- The mechanical proof, BOM, passport + QR codec, MCP server, landing-mark DST and
  host tests run and pass here. The WASM app builds with wasi-sdk 35 (5.3 KB).
- The firmware component is written against the SDK's real headers but hasn't been
  flashed: no pod hardware exists yet.
- Clamp force, comfort and wear on fabric are targets until the EVT rigs measure them.
- The renders are concepts made with Nano Banana 3 on Sloosh, not product photos.
- Bluorng appears as a reference silhouette and one sample passport. No partnership exists.
- The BLE GATT profile for non-Muse gadgets is proposed in `docs/ASSISTANTS.md`, not built.

Licences are in [LICENSE.md](LICENSE.md), and they're relaxed.

## Next steps (by choice, not done)

1. **A first brand.** A draft note to Bluorng is in `docs/outreach/bluorng.md`. It hasn't been sent.
2. **Hardware.** Print plates, build EVT pods, flash the component.
3. **Real budget.** Replace the drafted split in `docs/RESEARCH_PLAN.md` with quotes.

**Guides:** [How to change something](CONTRIBUTING.md) · [notes for agents](AGENTS.md) · [whose work we use](THIRD-PARTY.md)
