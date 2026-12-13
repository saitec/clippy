# Clippy research plan

**Twelve months, one question:** can a pod that twists onto any shirt, with nothing
added to the shirt, become the way people carry an assistant on their clothes?

Open to any assistant team (Muse, or anyone shipping an MCP client or a companion
gadget), to hardware programmes and to streetwear labels.

## The one-paragraph version

Clothes are the most personal thing people own, and they still can't tell you
anything. Past attempts put electronics inside one brand's garment: Jacquard's cuff
tag, Goodbite's sewn-in screens. That made every shirt a gadget and every gadget a
single-brand bet. Clippy needs nothing from the shirt. A soft passive plate goes
inside, a 34 mm pod twists on from outside through the fabric, and the garment's
story rides on a QR code on its tag. One $9 to $14 pod moves between every shirt
you own. It runs Muse today, and its wardrobe is plain JSON that any assistant can use.

## What exists today (in this repo)

| Piece | State |
|---|---|
| Twist-lock spec (`dims.json`) and its proof (`check_dims.py`) | Done. Every fabric from 0.15 to 1.0 mm locks between 30° and 64°; Hall field 41 to 59 mT locked, 2.4 mT at 15 mm. |
| Priced BOM: pod LITE, pod FACE, back plate | Done. $8.72 / $13.61 with a plate; $0.20 per extra plate. |
| Passport v2 + tag QR, Python and C codecs | Done. Host test is byte-identical, QR included. |
| MCP server | Done. Six tools, self-test passes. |
| ESP-IDF component, overlays, device guide | Written against the SDK's headers, not yet on hardware. |
| WASM garment app | Built with wasi-sdk 35: 5.3 KB. |
| Three.js lab + presentation site | Done. |
| Concept renders | 8, Nano Banana 3 on Sloosh. |

## Milestones

| Months | Milestone | Exit criteria |
|---|---|---|
| 1 to 3 | **EVT** | 50 pods, 200 MJF nylon plates. 15 N pull-off and 6 N·cm twist-off held across 12 fabrics after 1,000 cycles. No false locks next to phones, laptops or bag magnets. |
| 4 to 6 | **DVT** | Two-shot tooled shell with the POM cup. FCC/CE pre-scan passed. 30 wearers for 4 weeks, with Muse and with an MCP assistant. |
| 7 to 9 | **Brand capsules** | Three labels, 300 numbered pieces each: signed QR tags, a plate in the box, one with a landing mark. |
| 10 to 12 | **Open** | 1,000 pods. Passport spec v1.0, BLE GATT profile for other gadgets, results published. |

## Questions the study answers

1. **Does the clamp mark the fabric?** Pressure on silk, mohair, printed jersey and
   bonded prints after 8 hours of wear.
2. **Will it stay on?** Pull-off and twist-off through 0.15 to 1.0 mm, new and after
   1,000 cycles. Does the 5° ratchet survive sweat and grit?
3. **Will people say what they wear?** How often wearers pick the garment by voice
   versus scanning, and how often the wardrobe is wrong.
4. **Does the plate feel right?** Comfort of a 36 mm disc against skin, by body type
   and activity.
5. **Does one format carry across assistants?** The same six verbs through Muse and
   through MCP: what breaks, what each assistant needs added.

## Budget (draft, to be replaced with quotes)

| Line | USD |
|---|---|
| Engineering: firmware, RF tuning, mechanical, 12 months part-time | 58,000 |
| Certification: FCC, CE, IC, BIS (India), batteries (UN38.3) | 60,000 |
| EVT/DVT builds, plate and shell tooling, 1,000-pod pilot | 38,000 |
| Wear study and brand pilots: wearers, blanks, tags, rigs | 24,000 |
| **Total** | **180,000** |

## Risks and what we do about them

- **Fabric damage.** Lugs and plate face are TPU-capped; the ramp stops on fabric
  pressure, not a fixed depth. EVT measures marks before anyone wears it for a day.
- **Falling off.** The 5° ratchet plus pinch; pull and twist rigs gate EVT.
- **Wrong shirt.** The pod never guesses: if nothing is chosen, the assistant asks.
- **Battery and certification.** One proven 120 mAh cell, an off-the-shelf charger,
  certification spread over the first 100k pods. The plate is passive and needs none.
- **Privacy.** The wardrobe sits in encrypted NVS. A passport holds no personal data;
  the brand's HMAC tag only proves the brand wrote it.

## Contact

Reach out through the repo. We'd love to show you the lab live.
