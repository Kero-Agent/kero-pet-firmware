#include <string.h>
#include "servo.h"
#include "pca9685.h"
#include "board.h"
#include "esp_log.h"
#include "esp_check.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"

static const char *TAG = "servo";

#define PULSE_HARD_MIN_US   400
#define PULSE_HARD_MAX_US   2600
#define SPIN_DEFAULT_MS     300
#define SPIN_MAX_MS         5000
#define SPIN_RAW_PULSE_MS   1000    /* "servo us" on a spinning servo stops by itself after this */

#define NVS_NAMESPACE       "servo"
#define NVS_KEY             "cfg"
#define NVS_VERSION         1

static const servo_config_t DEFAULT_CONFIG = {
    .type = SERVO_TYPE_ANGLE,
    .min_us = 500,
    .max_us = 2500,
    .range_deg = 180.0f,
    .limit_min_deg = 0.0f,
    .limit_max_deg = 180.0f,
    .trim_us = 0,
    .invert = false,
    .stop_us = 1500,
    .spin_us = 400,
};

typedef struct {
    uint32_t version;
    servo_config_t cfg[SERVO_COUNT];
} stored_t;

static servo_config_t s_cfg[SERVO_COUNT];
static uint16_t s_pulse[SERVO_COUNT];
static esp_timer_handle_t s_stop_timer[SERVO_COUNT];
static bool s_ready;

static bool config_is_valid(const servo_config_t *c)
{
    return (c->type == SERVO_TYPE_ANGLE || c->type == SERVO_TYPE_SPIN)
           && c->range_deg >= 10.0f && c->range_deg <= 3600.0f && c->max_us > c->min_us
           && c->stop_us >= 1000 && c->stop_us <= 2000 && c->spin_us >= 50 && c->spin_us <= 1000;
}

/* ---------- settings kept in flash ---------- */

static void load_config(void)
{
    for (int i = 0; i < SERVO_COUNT; i++) {
        s_cfg[i] = DEFAULT_CONFIG;
    }
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    nvs_handle_t h;
    if (err != ESP_OK || nvs_open(NVS_NAMESPACE, NVS_READONLY, &h) != ESP_OK) {
        return;     /* nothing stored yet */
    }
    stored_t st;
    size_t len = sizeof(st);
    if (nvs_get_blob(h, NVS_KEY, &st, &len) == ESP_OK && len == sizeof(st) && st.version == NVS_VERSION) {
        for (int i = 0; i < SERVO_COUNT; i++) {
            if (config_is_valid(&st.cfg[i])) {
                s_cfg[i] = st.cfg[i];
            }
        }
        ESP_LOGI(TAG, "settings loaded from flash");
    }
    nvs_close(h);
}

static void save_config(void)
{
    stored_t st;
    memset(&st, 0, sizeof(st));     /* no stray padding bytes in flash */
    st.version = NVS_VERSION;
    for (int i = 0; i < SERVO_COUNT; i++) {
        st.cfg[i] = s_cfg[i];
    }
    nvs_handle_t h;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &h);
    if (err == ESP_OK) {
        err = nvs_set_blob(h, NVS_KEY, &st, sizeof(st));
        if (err == ESP_OK) {
            err = nvs_commit(h);
        }
        nvs_close(h);
    }
    if (err != ESP_OK) {
        ESP_LOGW(TAG, "settings not saved: %s", esp_err_to_name(err));
    }
}

/* ---------- pulses ---------- */

static void stop_timer_expired(void *arg)
{
    const uint8_t id = (uint8_t)(uintptr_t)arg;
    if (pca9685_set_duty(BOARD_PCA_CH_SERVO0 + id, 0) == ESP_OK) {
        s_pulse[id] = 0;
    }
}

static void disarm(uint8_t id)
{
    if (s_stop_timer[id]) {
        esp_timer_stop(s_stop_timer[id]);
    }
}

static esp_err_t write_pulse(uint8_t id, uint16_t pulse_us)
{
    if (pulse_us < PULSE_HARD_MIN_US) {
        pulse_us = PULSE_HARD_MIN_US;
    }
    if (pulse_us > PULSE_HARD_MAX_US) {
        pulse_us = PULSE_HARD_MAX_US;
    }
    ESP_RETURN_ON_ERROR(pca9685_set_pulse_us(BOARD_PCA_CH_SERVO0 + id, pulse_us), TAG, "write failed");
    s_pulse[id] = pulse_us;
    return ESP_OK;
}

bool servo_is_ready(void)
{
    return s_ready;
}

esp_err_t servo_init(void)
{
    ESP_RETURN_ON_FALSE(pca9685_is_ready(), ESP_ERR_INVALID_STATE, TAG, "pca9685 is not ready");
    const float f = pca9685_get_frequency();
    if (f < 45.0f || f > 60.0f) {
        ESP_LOGW(TAG, "PWM frequency is %.1f Hz, servos expect about 50 Hz", f);
    }
    load_config();
    for (int i = 0; i < SERVO_COUNT; i++) {
        if (!s_stop_timer[i]) {
            const esp_timer_create_args_t args = { .callback = stop_timer_expired, .arg = (void *)(uintptr_t)i, .name = "servo_stop" };
            ESP_RETURN_ON_ERROR(esp_timer_create(&args, &s_stop_timer[i]), TAG, "stop timer %d", i);
        }
        s_pulse[i] = 0;
        ESP_RETURN_ON_ERROR(pca9685_set_duty(BOARD_PCA_CH_SERVO0 + i, 0), TAG, "release %d failed", i);
    }
    s_ready = true;
    ESP_LOGI(TAG, "%d servos ready, all released", SERVO_COUNT);
    return ESP_OK;
}

esp_err_t servo_set_pulse_us(uint8_t id, uint16_t pulse_us)
{
    ESP_RETURN_ON_FALSE(s_ready, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    ESP_RETURN_ON_FALSE(id < SERVO_COUNT, ESP_ERR_INVALID_ARG, TAG, "bad servo id %d", id);
    disarm(id);
    ESP_RETURN_ON_ERROR(write_pulse(id, pulse_us), TAG, "pulse");
    if (s_cfg[id].type == SERVO_TYPE_SPIN) {
        /* a pulse is a speed for this servo: never leave it running */
        esp_timer_start_once(s_stop_timer[id], (uint64_t)SPIN_RAW_PULSE_MS * 1000);
    }
    return ESP_OK;
}

esp_err_t servo_set_angle(uint8_t id, float deg)
{
    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (id >= SERVO_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }
    const servo_config_t *c = &s_cfg[id];
    if (c->type != SERVO_TYPE_ANGLE) {
        return ESP_ERR_NOT_SUPPORTED;   /* it has no angle: a pulse would make it turn until something stops it */
    }
    if (deg < c->limit_min_deg) {
        deg = c->limit_min_deg;
    }
    if (deg > c->limit_max_deg) {
        deg = c->limit_max_deg;
    }
    if (c->invert) {
        deg = c->range_deg - deg;
    }
    const float us = c->min_us + (c->max_us - c->min_us) * deg / c->range_deg + c->trim_us;
    return write_pulse(id, (uint16_t)(us + 0.5f));
}

esp_err_t servo_spin(uint8_t id, int percent, uint32_t duration_ms)
{
    if (!s_ready) {
        return ESP_ERR_INVALID_STATE;
    }
    if (id >= SERVO_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }
    const servo_config_t *c = &s_cfg[id];
    if (c->type != SERVO_TYPE_SPIN) {
        return ESP_ERR_NOT_SUPPORTED;
    }
    if (percent == 0) {
        return servo_release(id);       /* no pulses: stopped for certain, whatever the neutral point is */
    }
    percent = percent < -100 ? -100 : (percent > 100 ? 100 : percent);
    if (c->invert) {
        percent = -percent;
    }
    if (duration_ms == 0) {
        duration_ms = SPIN_DEFAULT_MS;
    }
    if (duration_ms > SPIN_MAX_MS) {
        duration_ms = SPIN_MAX_MS;
    }
    disarm(id);
    ESP_RETURN_ON_ERROR(write_pulse(id, (uint16_t)((int)c->stop_us + (int)c->spin_us * percent / 100)), TAG, "pulse");
    return esp_timer_start_once(s_stop_timer[id], (uint64_t)duration_ms * 1000);
}

esp_err_t servo_release(uint8_t id)
{
    ESP_RETURN_ON_FALSE(s_ready, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    ESP_RETURN_ON_FALSE(id < SERVO_COUNT, ESP_ERR_INVALID_ARG, TAG, "bad servo id %d", id);
    disarm(id);
    ESP_RETURN_ON_ERROR(pca9685_set_duty(BOARD_PCA_CH_SERVO0 + id, 0), TAG, "write failed");
    s_pulse[id] = 0;
    return ESP_OK;
}

esp_err_t servo_release_all(void)
{
    esp_err_t ret = ESP_OK;
    for (uint8_t i = 0; i < SERVO_COUNT; i++) {
        const esp_err_t err = servo_release(i);
        if (err != ESP_OK) {
            ret = err;
        }
    }
    return ret;
}

uint16_t servo_get_pulse_us(uint8_t id)
{
    return id < SERVO_COUNT ? s_pulse[id] : 0;
}

esp_err_t servo_get_config(uint8_t id, servo_config_t *out)
{
    if (id >= SERVO_COUNT || !out) {
        return ESP_ERR_INVALID_ARG;
    }
    *out = s_cfg[id];
    return ESP_OK;
}

esp_err_t servo_set_config(uint8_t id, const servo_config_t *cfg)
{
    if (id >= SERVO_COUNT || !cfg || !config_is_valid(cfg)) {
        return ESP_ERR_INVALID_ARG;
    }
    const servo_config_t *old = &s_cfg[id];
    const bool same = old->type == cfg->type && old->min_us == cfg->min_us && old->max_us == cfg->max_us
                      && old->range_deg == cfg->range_deg && old->limit_min_deg == cfg->limit_min_deg
                      && old->limit_max_deg == cfg->limit_max_deg && old->trim_us == cfg->trim_us
                      && old->invert == cfg->invert && old->stop_us == cfg->stop_us && old->spin_us == cfg->spin_us;
    if (same) {
        return ESP_OK;      /* the web console sends its settings at every connect: no flash write for that */
    }
    if (old->type != cfg->type && s_ready) {
        servo_release(id);  /* the pulse it holds means something else now */
    }
    s_cfg[id] = *cfg;
    save_config();
    return ESP_OK;
}

esp_err_t servo_center_here(uint8_t id)
{
    if (id >= SERVO_COUNT) {
        return ESP_ERR_INVALID_ARG;
    }
    if (s_cfg[id].type != SERVO_TYPE_ANGLE) {
        return ESP_ERR_NOT_SUPPORTED;
    }
    if (s_pulse[id] == 0) {
        return ESP_ERR_INVALID_STATE;
    }
    servo_config_t c = s_cfg[id];
    c.trim_us = (int16_t)((int)s_pulse[id] - ((int)c.min_us + (int)c.max_us) / 2);
    return servo_set_config(id, &c);
}
