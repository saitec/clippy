# Putting Clippy into the Muse gadget SDK

Clippy doesn't fork Muse. It drops into a checkout of
[facebookincubator/muse-gadget-sdk](https://github.com/facebookincubator/muse-gadget-sdk)
(Apache-2.0, ESP-IDF v6.0.x) as one component (`clippy_mount`), two board overlays, one device guide
and one WASM app. The SDK core needs two small edits.

## 1. Copy the files in

```bash
SDK=~/src/muse-gadget-sdk
cp -r components/clippy_mount           $SDK/components/
cp muse-overlay/devices/sdkconfig.clippy-pod*  $SDK/devices/
cp muse-overlay/devices/guides/clippy.md       $SDK/devices/guides/
cp apps/garment.c                           $SDK/apps/garment/main.c
```

## 2. Edit one: start the mount driver from the board hook

The SDK calls `board_capabilities_init()` once the capabilities registry is up.
That's where drivers register their devices. Add:

```c
#if CONFIG_CLIPPY_MOUNT
#include "clippy_mount.h"
#endif

void board_capabilities_init(void)
{
    /* ...existing registrations... */
#if CONFIG_CLIPPY_MOUNT
    ESP_ERROR_CHECK(clippy_mount_start());
#endif
}
```

`clippy_mount_start()` spawns the `clp_mount` task (3 KB stack, priority 3).
It polls the Hall switch every 100 ms (locked after 300 ms of steady field),
re-benchmarks the touch ring on lock, loads the wardrobe from NVS and registers
the `garment` and `vibration` capabilities. The `garment` description is
rebuilt whenever the lock or the chosen garment changes, so Muse always knows
what the wearer has on.

## 3. Edit two: advertise and route the garment commands

In `noise_control.cpp`, where the command list gets built:

```cpp
#if CONFIG_CLIPPY_MOUNT
#include "clippy_muse.h"
#endif
/* after the SDK's own add_command(...) calls */
#if CONFIG_CLIPPY_MOUNT
clippy_advertise_commands(commands, add_command);
#endif
```

In `app.c`, at the top of `static cJSON *on_ws_command(command, params, request_id, session_generation)`:

```c
#if CONFIG_CLIPPY_MOUNT
cJSON *clp = clippy_handle_command(command, params, request_id, session_generation);
if (clp) return clp;
#endif
```

All five commands (`garment.passport`, `.wardrobe`, `.add`, `.wear`, `.forget`)
are a few NVS reads or one small write, so they answer straight away. Anything
slower would return `{"_async": true}` and reply later through
`noise_ctrl_send_command_result(session_generation, request_id, result)`.

## 4. FACE only: the display

The 1.07" round AMOLED uses a CO5300 controller over QSPI. The SDK already ships
a board file for a round CO5300-family panel (the Waveshare 1.75" overlay).
Copy that panel init, change the resolution to 240×240, and point the pins at
the ones in [`hardware/PINOUT.md`](../hardware/PINOUT.md).

## 5. Build

```bash
cd $SDK
# LITE
SDKCONFIG_DEFAULTS="sdkconfig.defaults;devices/sdkconfig.clippy-pod" idf.py set-target esp32s3 build
# FACE
SDKCONFIG_DEFAULTS="sdkconfig.defaults;devices/sdkconfig.muse;devices/sdkconfig.muse-apps;devices/sdkconfig.clippy-pod;devices/sdkconfig.clippy-pod-face" idf.py build
idf.py -p /dev/cu.usbmodem* flash monitor
```

The WASM app builds with the SDK's own `sdk/build.py garment`, which uses
wasi-sdk's clang and also checks imports against `api.capabilities.json`. Without the SDK
tooling, `firmware/apps/Makefile` does the same compile and link:

```bash
make -C apps WASI_SDK=~/wasi-sdk-35.0 MUSE_SDK=$SDK/apps/sdk
```

Built here with wasi-sdk 35, the app comes out at 5.3 KB. It imports only from
`gadget` (21 functions, all declared in `gadget.h`), exports `memory`, `on_start`,
`on_event` and `on_stop`, and carries its `gadget.manifest` section.

## 6. Test without hardware

```bash
make -C tests test          # C passport + QR codec vs tools/passport.py, byte for byte
python3 ../tools/passport.py selftest
python3 ../tools/check_dims.py
```

## 7. Add a garment

The shirt has no chip. Its passport is the QR on the hang tag:

```bash
BRAND_KEY=... python3 tools/passport.py qr tools/examples/brc-tee-0142.json --key-env BRAND_KEY
# CLP2:Q0wC...   print it as a QR on the tag, or behind a URL: https://<brand>/p#CLP2:...
```

The phone scans it and calls `garment.add {qr: "..."}`; the pod stores it in
NVS (encrypted, 16 slots) and wears it. No phone? Any assistant on the MCP
server can do the same (`docs/ASSISTANTS.md`).
