/*
 * Clippy mount driver: lock detection (Hall switch), touch ring, haptics,
 * the wardrobe in NVS, and the "garment" + "vibration" devices in Muse's
 * capabilities registry.
 *
 * Threading: one task (clp_mount, 3 KB stack, priority 3) owns the Hall pin,
 * the motor and NVS writes. Registry callbacks never block: they read the
 * snapshot under a spinlock or post to the task's queue, as
 * capabilities_registry.h asks.
 *
 * (c) 2026 the Clippy crew. Apache-2.0.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cJSON.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include "nvs.h"
#include "capabilities_registry.h"
#include "clippy_mount.h"
#include "touch_ring.h"

static const char *TAG = "clippy";

#define POLL_MS 100
#define LOCK_DEBOUNCE 3          /* 300 ms of steady field before we call it locked */
#define DOUBLE_TAP_MS 350
#define LONG_TOUCH_MS 700
#define NVS_NS "clippy"

typedef enum { MSG_TOUCH_DOWN, MSG_TOUCH_UP, MSG_BUZZ, MSG_WEARING } msg_kind_t;
typedef struct { msg_kind_t kind; int64_t t_us; int arg; } msg_t;

static QueueHandle_t s_q;
static portMUX_TYPE s_lock = portMUX_INITIALIZER_UNLOCKED;
static bool s_locked, s_have, s_started;
static clp_passport_t s_wear;
static char s_desc[2][240];
static int s_desc_i;

/* ---- registry: "garment" ------------------------------------------------ */

static const capability_field_t k_fields[] = {
    {"locked", "", 0, 1},
    {"garment_type", "", 0, 6},
    {"serial", "", 0, 0},
    {"drop_size", "", 0, 0},
    {"fabric_gsm", "g/m2", 0, 600},
};
static const char *const k_events[] = {"locked", "unlocked", "touch", "double_touch", "long_touch", "wearing"};

static int garment_read(const capability_t *dev, float *v);
static int garment_start(const capability_t *dev, int rate_hz);
static void garment_stop(const capability_t *dev);

static capability_t s_garment = {
    .name = "garment",
    .desc = "Clippy pod. Not on a garment.",
    .fields = k_fields, .n_fields = 5, .rate = 0,
    .events = k_events, .n_events = 6,
    .read = garment_read, .start = garment_start, .stop = garment_stop,
};
static volatile bool s_streaming;

static int garment_read(const capability_t *dev, float *v)
{
    (void)dev;
    portENTER_CRITICAL(&s_lock);
    v[0] = s_locked ? 1.f : 0.f;
    v[1] = s_have ? (float)s_wear.garment_type : -1.f;
    v[2] = s_have ? (float)s_wear.serial : 0.f;
    v[3] = s_have ? (float)s_wear.drop_size : 0.f;
    v[4] = s_have ? (float)s_wear.fabric_gsm : 0.f;
    portEXIT_CRITICAL(&s_lock);
    return 5;
}
static int garment_start(const capability_t *dev, int rate_hz) { (void)dev; (void)rate_hz; s_streaming = true; return 0; }
static void garment_stop(const capability_t *dev) { (void)dev; s_streaming = false; }

/* ---- registry: well-known "vibration" (exact fields from api.json) ------- */

static const capability_field_t k_buzz_params[] = {{"ms", "ms", 1, 1000}};
static const capability_action_t k_buzz[] = {{"buzz", "Buzzes; a new buzz replaces one still running.", k_buzz_params, 1, false}};
static int vib_call(const capability_t *dev, int action, const float *p, int n, const char *text)
{
    (void)dev; (void)text;
    if (action != 0 || n < 1) return -1;
    msg_t m = {.kind = MSG_BUZZ, .arg = (int)p[0]};
    return xQueueSend(s_q, &m, 0) == pdTRUE ? 0 : -1;
}
static capability_t s_vibration = {
    .name = "vibration", .desc = "Coin motor inside the Clippy pod, felt against the chest.",
    .actions = k_buzz, .n_actions = 1, .call = vib_call,
};

/* ---- helpers --------------------------------------------------------------- */

static void emit(clp_event_t e)
{
    if (s_streaming) capabilities_registry_event(&s_garment, (int)e);
}

static void set_desc(void)
{
    char *d = s_desc[s_desc_i ^= 1];
    char what[160] = "nothing chosen from the wardrobe yet";
    if (s_have) {
        char run[32] = "open run";
        if (s_wear.drop_size) snprintf(run, sizeof run, "#%lu of %u", (unsigned long)s_wear.serial, s_wear.drop_size);
        snprintf(what, sizeof what, "%s (%s, %u gsm, %s). Story: %s", s_wear.title,
                 clp_garment_type_name(s_wear.garment_type), s_wear.fabric_gsm, run, s_wear.story);
    }
    snprintf(d, sizeof s_desc[0], "Clippy pod. %s Wearing: %s.", s_locked ? "Locked on a garment." : "Not on a garment.", what);
    s_garment.desc = d;    /* pointer store is atomic on Xtensa; readers see old or new, never torn */
}

static void buzz(int ms)
{
    if (ms < 1) ms = 1;
    if (ms > 1000) ms = 1000;
    gpio_set_level(CONFIG_CLIPPY_HAPTIC_GPIO, 1);
    vTaskDelay(pdMS_TO_TICKS(ms));
    gpio_set_level(CONFIG_CLIPPY_HAPTIC_GPIO, 0);
}

/* Touch callbacks run in ISR context: only post. */
static void on_touch(bool down)
{
    msg_t m = {.kind = down ? MSG_TOUCH_DOWN : MSG_TOUCH_UP, .t_us = esp_timer_get_time()};
    BaseType_t woke = pdFALSE;
    xQueueSendFromISR(s_q, &m, &woke);
    if (woke) portYIELD_FROM_ISR();
}

/* DRV5032FA: open-drain, low while it sees >= 3.1 mT of either pole. */
static bool hall_sees_plate(void) { return gpio_get_level(CONFIG_CLIPPY_HALL_GPIO) == 0; }

static void task(void *arg)
{
    (void)arg;
    int steady = 0;
    int64_t down_at = 0, last_tap = 0;
    bool pending_tap = false;
    for (;;) {
        msg_t m;
        if (xQueueReceive(s_q, &m, pdMS_TO_TICKS(POLL_MS)) == pdTRUE) {
            switch (m.kind) {
            case MSG_TOUCH_DOWN: down_at = m.t_us; break;
            case MSG_TOUCH_UP:
                if (m.t_us - down_at >= LONG_TOUCH_MS * 1000LL) { emit(CLP_EVENT_LONG_TOUCH); pending_tap = false; }
                else if (pending_tap && m.t_us - last_tap <= DOUBLE_TAP_MS * 1000LL) { emit(CLP_EVENT_DOUBLE_TOUCH); pending_tap = false; }
                else { pending_tap = true; last_tap = m.t_us; }
                break;
            case MSG_BUZZ: buzz(m.arg); break;
            case MSG_WEARING: set_desc(); emit(CLP_EVENT_WEARING); break;
            }
        }
        if (pending_tap && esp_timer_get_time() - last_tap > DOUBLE_TAP_MS * 1000LL) {
            emit(CLP_EVENT_TOUCH);
            pending_tap = false;
        }

        /* Lock watch: the plate's magnet only reaches the Hall switch once twisted home. */
        bool here = hall_sees_plate();
        steady = (here != s_locked) ? steady + 1 : 0;
        if (steady >= LOCK_DEBOUNCE) {
            steady = 0;
            portENTER_CRITICAL(&s_lock);
            s_locked = here;
            portEXIT_CRITICAL(&s_lock);
            set_desc();
            if (here) {
                touch_ring_enable(on_touch);   /* re-benchmark now that there's a body behind the fabric */
                buzz(25);                      /* the "click" you feel when it locks */
                emit(CLP_EVENT_LOCKED);
            } else {
                touch_ring_disable();
                emit(CLP_EVENT_UNLOCKED);
            }
        }
    }
}

/* ---- wardrobe (NVS) ---------------------------------------------------------
 * Keys: "w0".."w15" hold 128-byte passports, "wear" holds the active uid (8 bytes). */

static void key_for(int i, char k[8]) { snprintf(k, 8, "w%d", i & 15); }

static int find_slot(nvs_handle_t h, const uint8_t uid[8], int *free_slot)
{
    if (free_slot) *free_slot = -1;
    for (int i = 0; i < CLP_WARDROBE_MAX; i++) {
        char k[8];
        uint8_t raw[CLP_PASSPORT_BYTES];
        size_t n = sizeof raw;
        key_for(i, k);
        if (nvs_get_blob(h, k, raw, &n) != ESP_OK || n != sizeof raw) {
            if (free_slot && *free_slot < 0) *free_slot = i;
            continue;
        }
        if (memcmp(raw + 104, uid, 8) == 0) return i;
    }
    return -1;
}

static void load_wearing(void)
{
    nvs_handle_t h;
    uint8_t uid[8];
    size_t n = sizeof uid;
    bool have = false;
    clp_passport_t p = {0};
    if (nvs_open(NVS_NS, NVS_READONLY, &h) == ESP_OK) {
        if (nvs_get_blob(h, "wear", uid, &n) == ESP_OK && n == 8) {
            int i = find_slot(h, uid, NULL);
            uint8_t raw[CLP_PASSPORT_BYTES];
            size_t m = sizeof raw;
            char k[8];
            key_for(i, k);
            have = i >= 0 && nvs_get_blob(h, k, raw, &m) == ESP_OK && clp_passport_decode(raw, &p) == ESP_OK;
        }
        nvs_close(h);
    }
    portENTER_CRITICAL(&s_lock);
    s_have = have;
    if (have) s_wear = p;
    portEXIT_CRITICAL(&s_lock);
    if (s_q) { msg_t m = {.kind = MSG_WEARING}; xQueueSend(s_q, &m, 0); }
}

esp_err_t clippy_wardrobe_add(const uint8_t raw[CLP_PASSPORT_BYTES], bool wear_now)
{
    clp_passport_t p;
    esp_err_t err = clp_passport_decode(raw, &p);
    if (err != ESP_OK) return err;
    nvs_handle_t h;
    if ((err = nvs_open(NVS_NS, NVS_READWRITE, &h)) != ESP_OK) return err;
    int free_slot, i = find_slot(h, p.uid, &free_slot);
    if (i < 0) i = free_slot;
    if (i < 0) { nvs_close(h); return ESP_ERR_NO_MEM; }          /* wardrobe full: forget something */
    char k[8];
    key_for(i, k);
    err = nvs_set_blob(h, k, raw, CLP_PASSPORT_BYTES);
    if (err == ESP_OK && wear_now) err = nvs_set_blob(h, "wear", p.uid, 8);
    if (err == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    if (err == ESP_OK && wear_now) load_wearing();
    return err;
}

esp_err_t clippy_wardrobe_wear(const uint8_t uid[8])
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    if (find_slot(h, uid, NULL) < 0) err = ESP_ERR_NOT_FOUND;
    else if ((err = nvs_set_blob(h, "wear", uid, 8)) == ESP_OK) err = nvs_commit(h);
    nvs_close(h);
    if (err == ESP_OK) load_wearing();
    return err;
}

esp_err_t clippy_wardrobe_forget(const uint8_t uid[8])
{
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NS, NVS_READWRITE, &h);
    if (err != ESP_OK) return err;
    int i = find_slot(h, uid, NULL);
    if (i < 0) { nvs_close(h); return ESP_ERR_NOT_FOUND; }
    char k[8];
    key_for(i, k);
    nvs_erase_key(h, k);
    uint8_t cur[8];
    size_t n = sizeof cur;
    if (nvs_get_blob(h, "wear", cur, &n) == ESP_OK && memcmp(cur, uid, 8) == 0) nvs_erase_key(h, "wear");
    err = nvs_commit(h);
    nvs_close(h);
    load_wearing();
    return err;
}

int clippy_wardrobe_list(clp_passport_t *out, int max)
{
    nvs_handle_t h;
    int count = 0;
    if (nvs_open(NVS_NS, NVS_READONLY, &h) != ESP_OK) return 0;
    for (int i = 0; i < CLP_WARDROBE_MAX && count < max; i++) {
        char k[8];
        uint8_t raw[CLP_PASSPORT_BYTES];
        size_t n = sizeof raw;
        key_for(i, k);
        if (nvs_get_blob(h, k, raw, &n) == ESP_OK && clp_passport_decode(raw, &out[count]) == ESP_OK) count++;
    }
    nvs_close(h);
    return count;
}

/* ---- public ---------------------------------------------------------------- */

esp_err_t clippy_mount_start(void)
{
    if (s_started) return ESP_OK;
    s_q = xQueueCreate(8, sizeof(msg_t));
    if (!s_q) return ESP_ERR_NO_MEM;

    gpio_config_t hall = {.pin_bit_mask = 1ULL << CONFIG_CLIPPY_HALL_GPIO, .mode = GPIO_MODE_INPUT,
                          .pull_up_en = GPIO_PULLUP_ENABLE};
    gpio_config(&hall);
    gpio_config_t hap = {.pin_bit_mask = 1ULL << CONFIG_CLIPPY_HAPTIC_GPIO, .mode = GPIO_MODE_OUTPUT};
    gpio_config(&hap);
    gpio_set_level(CONFIG_CLIPPY_HAPTIC_GPIO, 0);
    touch_ring_init(CONFIG_CLIPPY_TOUCH_CHANNEL);

    load_wearing();
    set_desc();
    if (!capabilities_registry_register(&s_garment)) ESP_LOGE(TAG, "registry refused garment");
    if (!capabilities_registry_find("vibration") && !capabilities_registry_register(&s_vibration))
        ESP_LOGE(TAG, "registry refused vibration");

    if (xTaskCreate(task, "clp_mount", 3072, NULL, 3, NULL) != pdPASS) return ESP_ERR_NO_MEM;
    s_started = true;
    ESP_LOGI(TAG, "mount driver up (Hall GPIO%d, touch ch%d)", CONFIG_CLIPPY_HALL_GPIO, CONFIG_CLIPPY_TOUCH_CHANNEL);
    return ESP_OK;
}

bool clippy_mount_locked(void) { return s_locked; }

bool clippy_mount_wearing(clp_passport_t *out)
{
    bool ok;
    portENTER_CRITICAL(&s_lock);
    ok = s_have;
    if (ok) *out = s_wear;
    portEXIT_CRITICAL(&s_lock);
    return ok;
}

char *clippy_passport_json(const clp_passport_t *p)
{
    char uid[17], tag[33];
    for (int i = 0; i < 8; i++) sprintf(uid + 2 * i, "%02x", p->uid[i]);
    for (int i = 0; i < 16; i++) sprintf(tag + 2 * i, "%02x", p->auth_tag[i]);
    cJSON *o = cJSON_CreateObject();
    cJSON_AddStringToObject(o, "uid", uid);
    cJSON_AddStringToObject(o, "title", p->title);
    cJSON_AddStringToObject(o, "type", clp_garment_type_name(p->garment_type));
    cJSON_AddNumberToObject(o, "brand_id", p->brand_id);
    cJSON_AddNumberToObject(o, "collab_id", p->collab_id);
    cJSON_AddNumberToObject(o, "sku_id", p->sku_id);
    cJSON_AddNumberToObject(o, "fabric_gsm", p->fabric_gsm);
    cJSON_AddNumberToObject(o, "made_yyww", p->made_yyww);
    cJSON_AddNumberToObject(o, "serial", p->serial);
    cJSON_AddNumberToObject(o, "drop_size", p->drop_size);
    cJSON_AddNumberToObject(o, "care_code", p->care_code);
    cJSON_AddStringToObject(o, "story", p->story);
    cJSON_AddStringToObject(o, "auth_tag", tag);
    char *s = cJSON_PrintUnformatted(o);
    cJSON_Delete(o);
    return s;
}
