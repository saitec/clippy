/*
 * Garment passport v2: a 128-byte record, carried as the QR on the hang tag
 * ("CLP2:" + base64url) and kept in the pod's wardrobe. Pure C, no ESP-IDF
 * calls, so tests/host_test.c builds it on a laptop.
 *
 * Layout (little-endian), mirrored exactly by tools/passport.py:
 *   0   2  magic "CL"
 *   2   1  version (2)
 *   3   1  flags (CLP_FLAG_*)
 *   4   2  brand_id
 *   6   2  collab_id
 *   8   4  sku_id
 *  12   1  garment_type
 *  13   2  fabric_gsm
 *  15   2  made_yyww
 *  17   4  serial
 *  21   2  drop_size
 *  23   1  care_code
 *  24  32  title  (UTF-8, NUL padded)
 *  56  32  story  (UTF-8, NUL padded)
 *  88  16  auth_tag = HMAC-SHA256(brand_key, bytes 0..87 || uid)[:16], checked by the brand
 * 104   8  uid (random per piece)
 * 112   8  reserved (zero)
 * 120   4  crc32 (zlib) over bytes 0..119
 * 124   4  reserved (zero)
 *
 * (c) 2026 the Clippy crew. Apache-2.0.
 */
#include <string.h>
#include "clippy_mount.h"

static uint16_t rd16(const uint8_t *p) { return (uint16_t)(p[0] | (p[1] << 8)); }
static uint32_t rd32(const uint8_t *p) { return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24); }
static void wr16(uint8_t *p, uint16_t v) { p[0] = (uint8_t)v; p[1] = (uint8_t)(v >> 8); }
static void wr32(uint8_t *p, uint32_t v) { for (int i = 0; i < 4; i++) p[i] = (uint8_t)(v >> (8 * i)); }

uint32_t clp_crc32(const uint8_t *data, size_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    for (size_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
    return ~crc;
}

static void copy_str(char *dst, const uint8_t *src, size_t n)
{
    memcpy(dst, src, n);
    dst[n] = '\0';
    /* Strip anything that isn't printable ASCII or a UTF-8 byte; keeps JSON and LVGL happy. */
    for (size_t i = 0; i < n && dst[i]; i++)
        if ((unsigned char)dst[i] < 0x20 || dst[i] == '"' || dst[i] == '\\') dst[i] = '_';
}

esp_err_t clp_passport_decode(const uint8_t raw[CLP_PASSPORT_BYTES], clp_passport_t *out)
{
    if (raw[0] != CLP_PASSPORT_MAGIC0 || raw[1] != CLP_PASSPORT_MAGIC1) return ESP_ERR_NOT_FOUND;
    if (raw[2] != CLP_PASSPORT_VERSION) return ESP_ERR_NOT_SUPPORTED;
    if (clp_crc32(raw, 120) != rd32(raw + 120)) return ESP_ERR_INVALID_CRC;

    memset(out, 0, sizeof *out);

    out->version = raw[2];
    out->flags = raw[3];
    out->brand_id = rd16(raw + 4);
    out->collab_id = rd16(raw + 6);
    out->sku_id = rd32(raw + 8);
    out->garment_type = raw[12];
    out->fabric_gsm = rd16(raw + 13);
    out->made_yyww = rd16(raw + 15);
    out->serial = rd32(raw + 17);
    out->drop_size = rd16(raw + 21);
    out->care_code = raw[23];
    copy_str(out->title, raw + 24, 32);
    copy_str(out->story, raw + 56, 32);
    memcpy(out->auth_tag, raw + 88, 16);
    memcpy(out->uid, raw + 104, 8);
    return ESP_OK;
}

esp_err_t clp_passport_encode(const clp_passport_t *in, uint8_t raw[CLP_PASSPORT_BYTES])
{
    memset(raw, 0, CLP_PASSPORT_BYTES);
    raw[0] = CLP_PASSPORT_MAGIC0;
    raw[1] = CLP_PASSPORT_MAGIC1;
    raw[2] = CLP_PASSPORT_VERSION;
    raw[3] = in->flags;
    wr16(raw + 4, in->brand_id);
    wr16(raw + 6, in->collab_id);
    wr32(raw + 8, in->sku_id);
    raw[12] = in->garment_type;
    wr16(raw + 13, in->fabric_gsm);
    wr16(raw + 15, in->made_yyww);
    wr32(raw + 17, in->serial);
    wr16(raw + 21, in->drop_size);
    raw[23] = in->care_code;
    strncpy((char *)raw + 24, in->title, 32);
    strncpy((char *)raw + 56, in->story, 32);
    memcpy(raw + 88, in->auth_tag, 16);
    memcpy(raw + 104, in->uid, 8);
    wr32(raw + 120, clp_crc32(raw, 120));
    return ESP_OK;
}

static int b64url(char c)
{
    if (c >= 'A' && c <= 'Z') return c - 'A';
    if (c >= 'a' && c <= 'z') return c - 'a' + 26;
    if (c >= '0' && c <= '9') return c - '0' + 52;
    if (c == '-') return 62;
    if (c == '_') return 63;
    return -1;
}

esp_err_t clp_passport_from_qr(const char *text, uint8_t raw[CLP_PASSPORT_BYTES])
{
    const char *p = strstr(text, "CLP2:");          /* the QR may be a URL with the payload after # */
    if (!p) return ESP_ERR_NOT_FOUND;
    p += 5;
    uint32_t acc = 0;
    int bits = 0, n = 0;
    for (; *p && n < CLP_PASSPORT_BYTES; p++) {
        int v = b64url(*p);
        if (v < 0) break;
        acc = (acc << 6) | (uint32_t)v;
        bits += 6;
        if (bits >= 8) { bits -= 8; raw[n++] = (uint8_t)(acc >> bits); }
    }
    if (n != CLP_PASSPORT_BYTES) return ESP_ERR_INVALID_SIZE;
    clp_passport_t check;
    return clp_passport_decode(raw, &check);
}

const char *clp_garment_type_name(uint8_t t)
{
    static const char *const names[] = {"tee", "oversized tee", "hoodie", "sweatshirt", "shirt", "jacket", "garment"};
    return names[t < 6 ? t : 6];
}
