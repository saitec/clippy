/*
 * Host test: the firmware's passport codec must agree byte-for-byte with
 * tools/passport.py, and read the hang-tag QR text the same way.
 * Run: make -C firmware/tests
 * (c) 2026 the Clippy crew. Apache-2.0.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "clippy_mount.h"

static int hexval(char c) { return c <= '9' ? c - '0' : (c | 32) - 'a' + 10; }

int main(int argc, char **argv)
{
    if (argc < 3 || strlen(argv[1]) != 256) { fprintf(stderr, "usage: host_test <256 hex> <QR text>\n"); return 2; }
    uint8_t py[CLP_PASSPORT_BYTES], c[CLP_PASSPORT_BYTES], q[CLP_PASSPORT_BYTES];
    for (int i = 0; i < CLP_PASSPORT_BYTES; i++) py[i] = (uint8_t)(hexval(argv[1][2 * i]) << 4 | hexval(argv[1][2 * i + 1]));

    clp_passport_t p = {0};
    assert(clp_passport_decode(py, &p) == ESP_OK);
    assert(strcmp(p.title, "Bluorng|Racing Club Tee") == 0);
    assert(strcmp(p.story, "clippy.wear/brc/07-0142") == 0);
    assert(p.garment_type == CLP_GARMENT_OVERSIZED_TEE);
    assert(p.fabric_gsm == 280 && p.made_yyww == 2651 && p.serial == 142 && p.drop_size == 500);
    assert(p.flags & CLP_FLAG_PLATE_INCLUDED);
    const uint8_t uid[8] = {0x2d, 0x4f, 0x3a, 0x1c, 0x0b, 0x00, 0x00, 0x71};
    assert(memcmp(p.uid, uid, 8) == 0);
    assert(strcmp(clp_garment_type_name(p.garment_type), "oversized tee") == 0);

    assert(clp_passport_encode(&p, c) == ESP_OK);
    assert(memcmp(py, c, CLP_PASSPORT_BYTES) == 0);          /* round trip is exact, tag and uid included */

    assert(clp_passport_from_qr(argv[2], q) == ESP_OK);      /* a URL around the payload is fine */
    assert(memcmp(py, q, CLP_PASSPORT_BYTES) == 0);
    assert(clp_passport_from_qr("https://example.com/no-payload", q) == ESP_ERR_NOT_FOUND);

    c[40] ^= 0x01;
    assert(clp_passport_decode(c, &p) == ESP_ERR_INVALID_CRC);

    puts("firmware passport codec ok: matches tools/passport.py byte for byte, QR included");
    return 0;
}
