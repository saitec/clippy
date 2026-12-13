# Brand kit

Everything a brand needs to make a drop Clippy-ready. Nothing changes on the
production line.

## The pitch, in three lines

1. Your shirt stays your shirt. Nothing is sewn in; the pod twists on through the fabric.
2. Each piece gets a passport on its tag: drop number, fabric, care and the story you write.
3. Anyone with a Clippy pod scans the tag once, and your piece can talk, with whichever assistant they use.

## Three ways in

| | Tag only | Clippy-ready drop | Landing mark |
|---|---|---|---|
| What you add | A QR on the hang tag or care label | QR + a back plate in the box | A stitched ring showing where the pod goes |
| Cost per piece | Printing only | About $0.20 for the plate | About $0.19 machine time + hooping |
| Passport | Signed with your key | Signed, numbered per piece | Same |
| Pod finish | Standard | Co-branded colourway | Standard |

## Making the tag

1. Write the passport as JSON (see `tools/examples/`): title as `Brand|Piece`
   (32 bytes), story link (32 bytes), type, fabric gsm, made week, serial, drop size,
   care code.
2. Sign and print:
   ```bash
   BRAND_KEY=... python3 tools/passport.py qr piece.json --key-env BRAND_KEY
   ```
   Print the `CLP2:...` text as a QR, on its own or behind your URL
   (`https://<you>/p#CLP2:...`). Error correction L fits a 22 mm square at 300 dpi.
3. Keep the key yourself. Clippy never holds it; assistants ask you to verify.

## The landing mark (optional)

`python3 embroidery/landing_mark.py --ticks` writes `embroidery/out/landing_mark.dst`:
a padded satin ring just outside the pod (Ø35 to Ø38.4 mm), a white outline and three
twist ticks. Two colours, about 1,100 stitches, 90 s on any commercial head. It is
decoration only: no hole, no conductive thread. Default placement is the left chest,
180 mm down from the high point shoulder and 95 mm from centre front.

## Outreach template

> Subject: let your next drop talk
>
> Hi {name},
>
> We're building Clippy: a small voice pod that twists onto any garment through the
> fabric, with nothing sewn in. Each piece's story, drop number and care ride on a QR
> on its tag, so the wearer's assistant can talk about it.
>
> We think {brand}'s {collection} would be a great first capsule. All it takes on
> your side is a QR on the tag. We'd send pods and plates so you can try it on your
> existing pieces.
>
> There's a 3D lab and lookbook here: {link}. Fifteen minutes next week?
>
> The Clippy crew

Use your own words and send it from your own address. Don't imply a brand is on board
until they've said yes in writing.

## Checklist before a drop

- [ ] QR scans from the finished tag at arm's length
- [ ] Passport copy written and signed with your key
- [ ] Pod tried on the heaviest and lightest fabric in the drop
- [ ] Care label: "Twist the pod off and take the plate out before washing"
