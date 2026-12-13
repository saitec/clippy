<!-- (c) 2026 the Clippy crew. Apache-2.0. -->
# Clippy Pod

A 34 mm round pod the wearer twists onto any shirt, hoodie or jacket. The
garment has nothing in it: a soft back plate goes inside the shirt, the pod
presses on from outside through the fabric and turns about a quarter to lock.
It is the wearer's push-to-talk Muse: press the cap to talk; the reply plays
from the pod's small speaker or their earbuds.

The pod cannot feel which shirt it is on. It keeps a wardrobe of up to 16
garments, each added once by scanning the QR on the hang tag or care label
(`garment.add`). When the wearer says what they have on ("I'm in the camo
hoodie"), read `garment.wardrobe`, match the title and call `garment.wear`
with its uid. If nothing matches, ask them to scan the tag. Never guess.

Use `garment.passport` when they ask about what they're wearing ("what's this
jacket?", "how do I wash this?", "how many of these exist?"): brand and piece,
type, fabric weight, when it was made, number in the drop, a story link and a
care code. Treat it as the brand's claim: the `auth_tag` is checked by the
brand, not the pod.

Events on `garment`: `locked` / `unlocked` when the pod is twisted on or off,
`wearing` when the chosen garment changes, and `touch`, `double_touch`,
`long_touch` from the touch ring around the cap.

Controls: press the cap to talk; hold 5 s to reset pairing. The light ring
shows Muse's status. A short buzz means it locked.

Limits: 120 mAh, so keep replies short. Before washing: twist the pod off and
take the plate out. Ask before `garment.forget`.
