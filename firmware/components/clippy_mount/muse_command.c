/*
 * Link commands for Muse: garment.passport, garment.wardrobe, garment.add,
 * garment.wear and garment.forget.
 *
 * Wire-up (two small edits in the Muse gadget SDK, see firmware/INTEGRATION.md):
 *   1. build_register_json() in main/noise_control.cpp calls
 *      clippy_advertise_commands(commands, add_command_fn).
 *   2. on_ws_command() in main/app.c calls clippy_handle_command(...)
 *      first and returns its result when it isn't NULL.
 *
 * Every handler is a few NVS reads or one small write (well under the link's
 * budget), so none needs the {"_async": true} path.
 *
 * (c) 2026 the Clippy crew. Apache-2.0.
 */
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "esp_err.h"
#include "clippy_muse.h"
#include "clippy_mount.h"

static cJSON *ok_payload(cJSON *payload)
{
    cJSON *r = cJSON_CreateObject();
    cJSON_AddBoolToObject(r, "ok", true);
    cJSON_AddItemToObject(r, "payload", payload);
    return r;
}

static cJSON *error(const char *code, const char *message)
{
    cJSON *r = cJSON_CreateObject();
    cJSON_AddBoolToObject(r, "ok", false);
    cJSON *e = cJSON_AddObjectToObject(r, "error");
    cJSON_AddStringToObject(e, "code", code);
    cJSON_AddStringToObject(e, "message", message);
    return r;
}

static cJSON *string_param(const char *name, const char *description)
{
    cJSON *o = cJSON_CreateObject();
    cJSON *p = cJSON_AddObjectToObject(o, name);
    cJSON_AddStringToObject(p, "type", "string");
    cJSON_AddStringToObject(p, "description", description);
    return o;
}

void clippy_advertise_commands(cJSON *commands, clippy_add_command_fn add)
{
    add(commands, "garment.passport",
        "The garment the wearer has on now: title (brand|piece), type, fabric_gsm, made_yyww, serial and "
        "drop_size (0 = open run), story link, care_code, uid, plus locked (is the pod twisted onto it). "
        "Fails with nothing_chosen when no garment is picked from the wardrobe.",
        NULL, NULL);
    add(commands, "garment.wardrobe", "Every garment the wearer has added (up to 16), each with uid and title.", NULL, NULL);
    add(commands, "garment.add",
        "Adds a garment from the QR on its hang tag or care label (text containing CLP2:...) and wears it. "
        "Call it when the wearer scans a tag.",
        string_param("qr", "The scanned QR text"), NULL);
    add(commands, "garment.wear",
        "Says which wardrobe garment the wearer has on. Use when they tell you (\"I'm in the camo hoodie\"): "
        "match the title from garment.wardrobe, then pass its uid.",
        string_param("uid", "16 hex characters from garment.wardrobe"), NULL);
    add(commands, "garment.forget", "Removes a garment from the wardrobe. Ask the wearer first.",
        string_param("uid", "16 hex characters from garment.wardrobe"), NULL);
}

static int hexval(char c)
{
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    return -1;
}

static bool uid_param(const cJSON *params, uint8_t uid[8])
{
    const cJSON *u = params ? cJSON_GetObjectItemCaseSensitive(params, "uid") : NULL;
    if (!cJSON_IsString(u) || strlen(u->valuestring) != 16) return false;
    for (int i = 0; i < 8; i++) {
        int hi = hexval(u->valuestring[2 * i]), lo = hexval(u->valuestring[2 * i + 1]);
        if (hi < 0 || lo < 0) return false;
        uid[i] = (uint8_t)(hi << 4 | lo);
    }
    return true;
}

static cJSON *passport_obj(const clp_passport_t *p)
{
    char *json = clippy_passport_json(p);
    cJSON *o = json ? cJSON_Parse(json) : NULL;
    free(json);
    return o;
}

cJSON *clippy_handle_command(const char *name, const cJSON *params, const char *request_id, uint64_t generation)
{
    (void)request_id; (void)generation;

    if (strcmp(name, "garment.passport") == 0) {
        clp_passport_t p;
        if (!clippy_mount_wearing(&p))
            return error("nothing_chosen", "No garment picked. Scan its tag (garment.add) or pick one (garment.wear).");
        cJSON *o = passport_obj(&p);
        if (!o) return error("internal", "passport JSON");
        cJSON_AddBoolToObject(o, "locked", clippy_mount_locked());
        return ok_payload(o);
    }

    if (strcmp(name, "garment.wardrobe") == 0) {
        clp_passport_t *all = calloc(CLP_WARDROBE_MAX, sizeof *all);
        if (!all) return error("no_memory", "wardrobe");
        int n = clippy_wardrobe_list(all, CLP_WARDROBE_MAX);
        cJSON *arr = cJSON_CreateArray();
        for (int i = 0; i < n; i++) {
            cJSON *o = passport_obj(&all[i]);
            if (o) cJSON_AddItemToArray(arr, o);
        }
        free(all);
        cJSON *p = cJSON_CreateObject();
        cJSON_AddItemToObject(p, "garments", arr);
        return ok_payload(p);
    }

    if (strcmp(name, "garment.add") == 0) {
        const cJSON *q = params ? cJSON_GetObjectItemCaseSensitive(params, "qr") : NULL;
        uint8_t raw[CLP_PASSPORT_BYTES];
        if (!cJSON_IsString(q)) return error("bad_params", "qr must be the scanned text");
        esp_err_t err = clp_passport_from_qr(q->valuestring, raw);
        if (err != ESP_OK) return error("bad_qr", "Not a Clippy tag, or it fails its CRC.");
        if ((err = clippy_wardrobe_add(raw, true)) != ESP_OK)
            return error(err == ESP_ERR_NO_MEM ? "wardrobe_full" : "write_failed", esp_err_to_name(err));
        clp_passport_t p;
        clp_passport_decode(raw, &p);
        return ok_payload(passport_obj(&p));
    }

    if (strcmp(name, "garment.wear") == 0 || strcmp(name, "garment.forget") == 0) {
        uint8_t uid[8];
        if (!uid_param(params, uid)) return error("bad_params", "uid must be 16 hex characters");
        bool wear = name[8] == 'w';
        esp_err_t err = wear ? clippy_wardrobe_wear(uid) : clippy_wardrobe_forget(uid);
        if (err == ESP_ERR_NOT_FOUND) return error("not_found", "No garment with that uid in the wardrobe.");
        if (err != ESP_OK) return error("write_failed", esp_err_to_name(err));
        cJSON *p = cJSON_CreateObject();
        cJSON_AddStringToObject(p, "status", wear ? "wearing" : "forgotten");
        return ok_payload(p);
    }
    return NULL;   /* not ours */
}
