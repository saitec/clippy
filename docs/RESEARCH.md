# Research notes and sources

What we looked at and what we took from it. Checked December 2026.

## Muse gadgets (Meta)

- SDK: https://github.com/facebookincubator/muse-gadget-sdk (Apache-2.0, ESP-IDF v6.0.x)
- Overview page: https://hicyou.com/muse-gadgets
- Console: gadgets.muse.ai

What we used:
- **Board overlays** `devices/sdkconfig.<board>` are layered over `sdkconfig.defaults`.
- **Capabilities registry** (`capability_t`, register / push / event). Muse reads each
  capability's description, so the `garment` capability's description carries the passport.
- **Device guide** of 4 KB or less. It tells Muse how to behave on this hardware.
- **Link commands** via `add_command` and `on_ws_command`. Long work returns `{"_async": true}`
  and answers later with `noise_ctrl_send_command_result`.
- **BLE audio with Opus**, so a coin-cell-class battery is realistic.
- **WASM apps** (`gadget.h`: `GADGET_MANIFEST`, `on_start/on_event/on_stop`, `dev_*`, `chat_*`, `ui_*`).
- Model ids must not start with `muse-`, so ours is `clippy-pod`.

## awesome-muse-code

- https://github.com/metacpp/awesome-muse-code. It's a list about the Muse Code coding
  agent, not the hardware SDK. The name is a coincidence. Nothing hardware-related was taken.

## Bluorng (reference brand)

- Indian streetwear label. Heavy oversized blanks, flock and puff print, embroidery,
  collaborations such as Diet Coke and Godzilla, and collections like Racing Club and Yacht.
  Hoodies cost about ₹14,000 to ₹16,000.
- We used the silhouettes and the price tier as a reference: a premium tee can easily carry
  a $9 pod and a $0.20 plate. **There is no affiliation.** The example passport uses their name as a placeholder.

## The Instagram reel in the brief

- instagram.com/reel/DfGpq2ATSav, read through Instagram's public embed view on 13 Dec 2026.
  It's by @evgen.slop_lab (about 24K followers) with @portallinkinpark, and had about 155K
  likes and 1.2K comments. The caption reads "Looney Tunes meets 2000s nu-metal". It's an
  AI animation that restages a 2000s nu-metal music video, set to Linkin Park's "In the End".
- What we took: AI-made, nostalgia-heavy short films pull huge attention for small creators.
  So every passport's story link can open a **drop film**: a 15 to 30 s AI-animated short set
  in the brand's own world. The pod can describe it, and the FACE pod can show its title card.
  Films use the brand's own characters and music, never borrowed IP. The reel borrows someone
  else's cartoon characters, which a brand drop has to avoid.

## Prior art

- **Goodbite** (goodbiteshop.com). Hong Kong brand selling garments with built-in emoji
  display panels, about $55 to $120, with a playful kids-and-teens look. It shows demand
  for expressive clothing. The electronics are permanent and the garment is the device.
- **Google Jacquard × Levi's.** A snap tag in a jacket cuff over conductive yarn. It has
  since been wound down. It shows touch-on-textile works and that single-brand lock-in
  limits reach.
- **Pin badges and magnet mounts.** Pins puncture the cloth. Magnet clips slide on knits,
  pull thin fabric out of shape and attract keys. A bayonet clamps through the cloth,
  holds its angle with a ratchet, and lets a small magnet serve only as a lock sensor.
- **Bayonet mounts.** Camera lenses and bottle caps: lugs pass slots, then a turn locks
  them. Clippy's twist is a lens mount with fabric in the gap, plus a helical ramp so the
  lock angle adapts to the fabric's thickness.

## Streetwear references for the lookbook (Dec 2026)

Browsed on 13 Dec 2026: Bluorng's current catalogue (nature-led graphics such as bird of
paradise, bonsai, deep-sea and aurora prints; mohair knits; a football-kit collab; basics in
chalk, ochre and espresso) and Hypebeast's December coverage (Tokyo camo meets Seoul ease,
hand-stitched sashiko football pieces, a glow-in-the-dark graphic tee, cycling capsules,
NFL capsules, heritage denim). The eight renders take the *themes* (botanical oversized
print, tiger camo, sashiko, retro kit, mohair, glow print) and use no brand's artwork or logo.

## Embroidery format (for the optional landing mark)

- Tajima DST: 512-byte header, 3-byte stitch records in balanced ternary, maximum
  ±12.1 mm per record, with jump, stop and end flags. Our generator writes and re-reads its
  own file within 0.07 mm.

## Parts used in costing

ESP32-S3R8, W25Q128JV, ES8311, NS4150B, analog MEMS microphone, TP4054, 120 mAh LiPo,
SK6805-EC15, CO5300 1.07" AMOLED, DRV5032FA Hall switch, POM bayonet insert; back plate in
glass-filled nylon with a TPU 85A overmould and an N52 Ø6 × 1.5 mm magnet. Prices are 10k-unit distributor or EMS estimates from December 2026.
Assumptions are listed in `web/data/bom.json` under `_assumptions`.

## Visuals

The eight concept renders were made with Nano Banana 3 (`gemini-nano-banana-3`) on Sloosh,
using ghost-mannequin, macro, exploded and flat-lay studio prompts. They contain no real
logos and show nothing added to the garments except the pod. The ten earlier renders, from
the embroidered-socket design, are kept in `renders/archive-v1-embroidered-socket/`.
