# Any assistant can hop on

Clippy is hardware plus a tiny, open data model, so it isn't tied to one
assistant. The pod runs Meta's open-source Muse gadget SDK because that is the
most complete open firmware for an assistant gadget today. The wardrobe, the
passport and the mount events are plain JSON that anything can use.

Three ways in, from most to least native:

| Route | Who it's for | What's here |
|---|---|---|
| **Muse, on the pod** | The pod as shipped | `garment` device in the capabilities registry, `garment.*` link commands, the device guide Muse reads (`firmware/muse-overlay/devices/guides/clippy.md`) |
| **MCP** | Any assistant with an MCP client: Claude Code, Claude Desktop, ChatGPT connectors, Gemini CLI, Cursor and so on | `tools/clippy_mcp.py`, stdio, standard library only |
| **Plain JSON** | Anything else: another gadget, a phone app, a shortcut | `schema/garment-passport.schema.json`, the `CLP2:` QR text, `tools/passport.py` |

The same six verbs everywhere:

| Verb | Pod (`garment.*`) | MCP tool |
|---|---|---|
| What am I wearing? | `garment.passport` | `get_garment` |
| What do I own? | `garment.wardrobe` | `list_wardrobe` |
| I scanned a tag | `garment.add {qr}` | `add_garment {qr}` |
| I'm in the camo hoodie | `garment.wear {uid}` | `wear {uid or title}` |
| How do I wash this? | `garment.passport` → `care_code` | `care` |
| Drop that one | `garment.forget {uid}` | `forget {uid}` |

## Claude Code (or Claude Desktop)

```bash
claude mcp add clippy -- python3 /path/to/clippy/tools/clippy_mcp.py --demo
```

`--demo` loads the six example garments from `tools/examples/` in memory.
Without it the wardrobe lives in `~/.clippy/wardrobe.json`. Then ask: "I'm
wearing the sashiko jacket today. How do I wash it?"

For Claude Desktop, put the same command in the `mcpServers` section of its
config file.

## ChatGPT, Gemini and other MCP clients

Point the client at the same command. Clients that only take remote servers
need a bridge that exposes a stdio server over HTTP. Any off-the-shelf MCP
stdio-to-HTTP proxy works, since the server uses only `initialize`,
`tools/list`, `tools/call` and `ping`. Check your client's current docs for
how it adds servers: this moves fast.

## Other gadgets and companions (Duet, Dots, Gemini Minis, your own)

We don't assume anything about how these work inside. What any of them needs
from Clippy is small:

1. **Read the tag.** The QR is `CLP2:` plus base64url of 128 bytes, often behind
   a URL (`https://<brand>/p#CLP2:...`). Decode it with `tools/passport.py` or
   the 60-odd lines of C in `firmware/components/clippy_mount/passport.c`.
2. **Know what's on.** Keep a `uid` → passport map and a `wearing` uid. That's
   the whole wardrobe.
3. **Optionally, talk to the pod.** Today the pod talks to Muse over the SDK's
   link. A small BLE GATT service for other hosts is on the research plan
   (below). It is not in the firmware yet.

### Proposed BLE GATT service (research plan, not built)

| Characteristic | Props | Payload |
|---|---|---|
| Lock state | read, notify | 1 byte: 0 off, 1 locked |
| Wearing | read, notify | 128-byte passport, or empty |
| Touch | notify | 1 byte: 2 tap, 3 double, 4 hold (same codes as `clp_event_t`) |
| Command | write | UTF-8 JSON: `{"cmd":"garment.wear","uid":"..."}` |

Same verbs, same JSON, so a host that speaks MCP and one that speaks GATT see
one model.

## Rules for any assistant

- **Never guess the shirt.** The pod can't feel which garment it's on. If the
  wearer hasn't said and nothing is chosen, ask, or ask them to scan the tag.
- **The passport is the brand's claim.** `auth_tag` is verified by the brand's
  key, which never leaves the brand. Don't call a piece authentic unless the
  brand's check says so.
- **Ask before `forget`.**
- **Keep it short.** The pod has a 120 mAh cell and a small speaker.
