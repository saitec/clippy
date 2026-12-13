/*
 * Touch ring: a copper ring on the top of the pod's PCB, right under the cap
 * rim (r 14.6..16.0 mm), read by the ESP32-S3 touch peripheral through
 * ESP-IDF's touch_sens driver. Nothing touch-related lives in the garment.
 *
 * Calibration: the benchmark is taken 300 ms after the pod locks onto a shirt
 * (the body behind the fabric shifts the baseline), and the active threshold
 * is 2% above it. Tune CLP_TOUCH_PERMILLE on hardware.
 *
 * Built against the touch_sens API from ESP-IDF v5.4; the Muse SDK pins
 * v6.0.3, which keeps it.
 *
 * (c) 2026 the Clippy crew. Apache-2.0.
 */
#include "sdkconfig.h"
#include "touch_ring.h"

#if CONFIG_CLIPPY_TOUCH
#include "driver/touch_sens.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define CLP_TOUCH_PERMILLE 20

static const char *TAG = "clp_touch";
static touch_sensor_handle_t s_sens;
static touch_channel_handle_t s_chan;
static int s_channel = -1;
static volatile touch_ring_cb_t s_cb;

static bool on_active(touch_sensor_handle_t sens, const touch_active_event_data_t *e, void *ctx)
{
    (void)sens; (void)e; (void)ctx;
    touch_ring_cb_t cb = s_cb;
    if (cb) cb(true);
    return false;
}

static bool on_inactive(touch_sensor_handle_t sens, const touch_inactive_event_data_t *e, void *ctx)
{
    (void)sens; (void)e; (void)ctx;
    touch_ring_cb_t cb = s_cb;
    if (cb) cb(false);
    return false;
}

void touch_ring_init(int channel)
{
    s_channel = channel;
}

void touch_ring_enable(touch_ring_cb_t cb)
{
    if (s_channel < 0 || s_sens) { s_cb = cb; return; }

    touch_sensor_sample_config_t sample[] = {TOUCH_SENSOR_V2_DEFAULT_SAMPLE_CONFIG(500, TOUCH_VOLT_LIM_L_0V5, TOUCH_VOLT_LIM_H_2V2)};
    touch_sensor_config_t sens_cfg = TOUCH_SENSOR_DEFAULT_BASIC_CONFIG(1, sample);
    if (touch_sensor_new_controller(&sens_cfg, &s_sens) != ESP_OK) { ESP_LOGE(TAG, "no controller"); return; }

    touch_channel_config_t chan_cfg = {
        .active_thresh = {1000},          /* replaced after the benchmark below */
        .charge_speed = TOUCH_CHARGE_SPEED_7,
        .init_charge_volt = TOUCH_INIT_CHARGE_VOLT_DEFAULT,
    };
    touch_sensor_new_channel(s_sens, s_channel, &chan_cfg, &s_chan);

    touch_sensor_filter_config_t filter = TOUCH_SENSOR_DEFAULT_FILTER_CONFIG();
    touch_sensor_config_filter(s_sens, &filter);

    touch_event_callbacks_t cbs = {.on_active = on_active, .on_inactive = on_inactive};
    touch_sensor_register_callbacks(s_sens, &cbs, NULL);

    touch_sensor_enable(s_sens);
    touch_sensor_start_continuous_scanning(s_sens);
    vTaskDelay(pdMS_TO_TICKS(300));

    uint32_t bench = 0;
    touch_channel_read_data(s_chan, TOUCH_CHAN_DATA_TYPE_BENCHMARK, &bench);
    chan_cfg.active_thresh[0] = bench * CLP_TOUCH_PERMILLE / 1000;
    touch_sensor_stop_continuous_scanning(s_sens);
    touch_sensor_disable(s_sens);
    touch_sensor_reconfig_channel(s_chan, &chan_cfg);
    touch_sensor_enable(s_sens);
    touch_sensor_start_continuous_scanning(s_sens);

    s_cb = cb;
    ESP_LOGI(TAG, "ring on ch%d, benchmark %lu, threshold %lu", s_channel, (unsigned long)bench,
             (unsigned long)chan_cfg.active_thresh[0]);
}

void touch_ring_disable(void)
{
    s_cb = NULL;
    if (!s_sens) return;
    touch_sensor_stop_continuous_scanning(s_sens);
    touch_sensor_disable(s_sens);
    touch_sensor_del_channel(s_chan);
    touch_sensor_del_controller(s_sens);
    s_sens = NULL;
    s_chan = NULL;
}

#else  /* touch ring compiled out */
void touch_ring_init(int channel) { (void)channel; }
void touch_ring_enable(touch_ring_cb_t cb) { (void)cb; }
void touch_ring_disable(void) {}
#endif
