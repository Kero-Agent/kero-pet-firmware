/**
 * Six hobby servos on PCA9685 channels 0..5 (connectors J4..J9 on the power board).
 * Servos start released (no pulses) and only move when commanded.
 *
 * Every channel has its own settings, because the servos differ:
 *   - an angle servo goes to a position; its travel (180, 270 ... degrees) and
 *     the pulse widths of both ends are set per channel
 *   - a spin servo (continuous rotation) has no position: the pulse sets how
 *     fast it turns. It only ever runs for a limited time and then stops by
 *     itself, so a lost connection cannot leave it running into the mechanism.
 * The settings are kept in flash (NVS) and survive a reset.
 */
#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

#define SERVO_COUNT 6

typedef enum {
    SERVO_TYPE_ANGLE = 0,   /* goes to an angle */
    SERVO_TYPE_SPIN = 1,    /* continuous rotation: speed only */
} servo_type_t;

typedef struct {
    servo_type_t type;
    /* angle servos */
    uint16_t min_us;        /* pulse at 0 degrees */
    uint16_t max_us;        /* pulse at range_deg */
    float    range_deg;     /* travel between min_us and max_us: 180, 270 ... */
    float    limit_min_deg; /* software end stops, protect the mechanism */
    float    limit_max_deg;
    int16_t  trim_us;       /* added to every pulse, for centring */
    /* both */
    bool     invert;        /* mirror the direction */
    /* spin servos */
    uint16_t stop_us;       /* pulse at which it stands still, about 1500 */
    uint16_t spin_us;       /* added to / taken from stop_us at full speed */
} servo_config_t;

/** Needs pca9685_init() first (50 Hz). Loads the settings from flash. All servos released. */
esp_err_t servo_init(void);

bool servo_is_ready(void);

/** Move to an angle; clamped to the software end stops. ESP_ERR_NOT_SUPPORTED for a spin servo. */
esp_err_t servo_set_angle(uint8_t id, float deg);

/**
 * Turn a spin servo: percent -100..100, 0 stops it. It stops by itself after
 * duration_ms (0 = 300 ms, at most 5000 ms) unless a new call arrives first.
 * ESP_ERR_NOT_SUPPORTED for an angle servo.
 */
esp_err_t servo_spin(uint8_t id, int percent, uint32_t duration_ms);

/**
 * Raw pulse width, clamped to 400..2600 us. Bypasses angle limits - for calibration.
 * A spin servo stops by itself one second later.
 */
esp_err_t servo_set_pulse_us(uint8_t id, uint16_t pulse_us);

/** Stop sending pulses: the servo goes limp. */
esp_err_t servo_release(uint8_t id);
esp_err_t servo_release_all(void);

/** Last commanded pulse in us, 0 when released. */
uint16_t servo_get_pulse_us(uint8_t id);

/** Per-servo settings. Changes apply to the next command and are written to flash. */
esp_err_t servo_get_config(uint8_t id, servo_config_t *out);
esp_err_t servo_set_config(uint8_t id, const servo_config_t *cfg);

/**
 * Make the position the servo holds right now its middle (range_deg / 2) by
 * changing the trim. ESP_ERR_INVALID_STATE when the servo is released,
 * ESP_ERR_NOT_SUPPORTED for a spin servo.
 */
esp_err_t servo_center_here(uint8_t id);

/** Console command: servo. */
void servo_register_commands(void);

#ifdef __cplusplus
}
#endif
