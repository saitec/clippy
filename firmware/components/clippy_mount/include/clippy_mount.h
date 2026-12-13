/*
 * Clippy mount driver for Muse gadgets (ESP32-S3).
 *
 * The garment carries nothing. A passive back plate goes inside the shirt;
 * the pod presses onto it through the fabric and twists to lock. A Hall
 * switch in the pod sees the plate's magnet only when it is locked.
 *
 * Which shirt? The pod can't feel that, so it keeps a small wardrobe of
 * garment passports in NVS. A passport comes from the QR code on the hang tag
 * or care label (tools/passport.py qr), added once from the phone, and the
 * wearer (or Muse, from "I'm in the camo hoodie") picks what they're wearing.
 *
 * This component:
 *   - watches the Hall switch and reports locked / unlocked,
 *   - reads the touch ring under the cap rim (tap, double tap, hold),
 *   - registers a "garment" device in Muse's capabilities registry,
 *   - exposes garment.* link commands (passport, wardrobe, add, wear, forget).
 *
 * (c) 2026 the Clippy crew. Apache-2.0, same as the Muse gadget SDK it plugs into.
 */
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define CLP_PASSPORT_BYTES 128
#define CLP_PASSPORT_MAGIC0 'C'
#define CLP_PASSPORT_MAGIC1 'L'
#define CLP_PASSPORT_VERSION 2
#define CLP_WARDROBE_MAX 16

typedef enum {
    CLP_GARMENT_TEE = 0,
    CLP_GARMENT_OVERSIZED_TEE = 1,
    CLP_GARMENT_HOODIE = 2,
    CLP_GARMENT_SWEATSHIRT = 3,
    CLP_GARMENT_SHIRT = 4,
    CLP_GARMENT_JACKET = 5,
    CLP_GARMENT_OTHER = 6,
} clp_garment_type_t;

/* Flags byte (passport offset 3). */
#define CLP_FLAG_PLATE_INCLUDED 0x01   /* the brand ships a back plate with the piece */
#define CLP_FLAG_LIMITED        0x04   /* numbered limited drop */
#define CLP_FLAG_COLLAB         0x08   /* collab_id is meaningful */

/* Decoded passport. Strings are NUL-terminated UTF-8. */
typedef struct {
    uint8_t uid[8];               /* random per piece, printed in the tag's QR; the wardrobe key */
    uint8_t version;
    uint8_t flags;
    uint16_t brand_id;
    uint16_t collab_id;
    uint32_t sku_id;
    uint8_t garment_type;         /* clp_garment_type_t */
    uint16_t fabric_gsm;
    uint16_t made_yyww;           /* e.g. 2651 = 2026 week 51 */
    uint32_t serial;              /* unit number within the drop */
    uint16_t drop_size;           /* 0 = open run */
    uint8_t care_code;            /* see tools/passport.py CARE */
    char title[33];               /* "Brand|Piece name" */
    char story[33];               /* short link slug, e.g. "clippy.wear/brc/07-0142" */
    uint8_t auth_tag[16];         /* brand HMAC over bytes 0..87 + uid, checked by the brand, never on-device */
} clp_passport_t;

typedef enum {
    CLP_EVENT_LOCKED = 0,
    CLP_EVENT_UNLOCKED = 1,
    CLP_EVENT_TOUCH = 2,
    CLP_EVENT_DOUBLE_TOUCH = 3,
    CLP_EVENT_LONG_TOUCH = 4,
    CLP_EVENT_WEARING = 5,        /* the active garment changed */
} clp_event_t;

/* Pure functions, shared with the host tests (no ESP-IDF needed). */
uint32_t clp_crc32(const uint8_t *data, size_t len);
esp_err_t clp_passport_decode(const uint8_t raw[CLP_PASSPORT_BYTES], clp_passport_t *out);
esp_err_t clp_passport_encode(const clp_passport_t *in, uint8_t raw[CLP_PASSPORT_BYTES]);
/* "CLP2:" + base64url(128 bytes), as printed in the hang-tag QR. */
esp_err_t clp_passport_from_qr(const char *text, uint8_t raw[CLP_PASSPORT_BYTES]);
const char *clp_garment_type_name(uint8_t t);

/* Driver. Call once from board_capabilities_init(). */
esp_err_t clippy_mount_start(void);

bool clippy_mount_locked(void);
bool clippy_mount_wearing(clp_passport_t *out);               /* false when nothing is chosen */

/* Wardrobe (NVS namespace "clippy"). */
esp_err_t clippy_wardrobe_add(const uint8_t raw[CLP_PASSPORT_BYTES], bool wear_now);
esp_err_t clippy_wardrobe_wear(const uint8_t uid[8]);
esp_err_t clippy_wardrobe_forget(const uint8_t uid[8]);
int clippy_wardrobe_list(clp_passport_t *out, int max);       /* returns count */

/* JSON helpers; caller frees with free(). */
char *clippy_passport_json(const clp_passport_t *p);

#ifdef __cplusplus
}
#endif
