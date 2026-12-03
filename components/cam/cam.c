#include "sdkconfig.h"
#include "kcam.h"
#include "board.h"
#include "esp_camera.h"
#include "driver/gpio.h"
#include "driver/i2c_master.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include "esp_log.h"
#include "esp_check.h"

static const char *TAG = "cam";

static bool s_ready;
static uint16_t s_pid;

bool kcam_is_ready(void)
{
    return s_ready;
}

uint16_t kcam_sensor_id(void)
{
    return s_pid;
}

esp_err_t kcam_init(void)
{
    if (s_ready) {
        return ESP_OK;
    }
    const camera_config_t cfg = {
        .pin_pwdn = -1,             /* tied low on the board */
        .pin_reset = -1,            /* RC only */
        .pin_xclk = BOARD_CAM_XCLK,
        .pin_sccb_sda = BOARD_CAM_SDA,
        .pin_sccb_scl = BOARD_CAM_SCL,
        .pin_d7 = BOARD_CAM_D7,
        .pin_d6 = BOARD_CAM_D6,
        .pin_d5 = BOARD_CAM_D5,
        .pin_d4 = BOARD_CAM_D4,
        .pin_d3 = BOARD_CAM_D3,
        .pin_d2 = BOARD_CAM_D2,
        .pin_d1 = BOARD_CAM_D1,
        .pin_d0 = BOARD_CAM_D0,
        .pin_vsync = BOARD_CAM_VSYNC,
        .pin_href = BOARD_CAM_HREF,
        .pin_pclk = BOARD_CAM_PCLK,
        .xclk_freq_hz = CONFIG_KERO_CAM_XCLK_MHZ * 1000 * 1000,
        .ledc_timer = BOARD_LEDC_TIMER_CAM,
        .ledc_channel = BOARD_LEDC_CH_CAM,
        .pixel_format = PIXFORMAT_RGB565,
        .frame_size = FRAMESIZE_QVGA,
        .jpeg_quality = 12,         /* unused: the GC2145 has no JPEG output */
        .fb_count = 2,
        .fb_location = CAMERA_FB_IN_PSRAM,
        .grab_mode = CAMERA_GRAB_LATEST,
        .sccb_i2c_port = BOARD_CAM_SCCB_PORT,   /* the library opens its own bus on the port chosen by CONFIG_SCCB_HARDWARE_I2C_PORT1 */
    };
    const esp_err_t err = esp_camera_init(&cfg);
    if (err != ESP_OK) {
        /* esp_camera_init() has already cleaned up after itself */
        ESP_LOGE(TAG, "esp_camera_init failed: %s - check the FPC direction and the 2.8 V / 1.8 V rails", esp_err_to_name(err));
        return err;
    }
    sensor_t *s = esp_camera_sensor_get();
    s_pid = s ? s->id.PID : 0;
    s_ready = true;
    ESP_LOGI(TAG, "sensor PID 0x%04X, QVGA RGB565, XCLK %d MHz", s_pid, CONFIG_KERO_CAM_XCLK_MHZ);
    return ESP_OK;
}

esp_err_t kcam_capture(kcam_frame_t *out)
{
    ESP_RETURN_ON_FALSE(s_ready, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    ESP_RETURN_ON_FALSE(out, ESP_ERR_INVALID_ARG, TAG, "null");
    camera_fb_t *fb = esp_camera_fb_get();
    ESP_RETURN_ON_FALSE(fb, ESP_ERR_TIMEOUT, TAG, "no frame (VSYNC / PCLK / data lines?)");
    out->data = fb->buf;
    out->len = fb->len;
    out->width = (uint16_t)fb->width;
    out->height = (uint16_t)fb->height;
    out->handle = fb;
    return ESP_OK;
}

void kcam_release(kcam_frame_t *frame)
{
    if (frame && frame->handle) {
        esp_camera_fb_return((camera_fb_t *)frame->handle);
        frame->handle = NULL;
    }
}

esp_err_t kcam_set_flip(bool hmirror, bool vflip)
{
    ESP_RETURN_ON_FALSE(s_ready, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    sensor_t *s = esp_camera_sensor_get();
    ESP_RETURN_ON_FALSE(s && s->set_hmirror && s->set_vflip, ESP_ERR_NOT_SUPPORTED, TAG, "sensor has no flip control");
    ESP_RETURN_ON_FALSE(s->set_hmirror(s, hmirror) == 0, ESP_FAIL, TAG, "hmirror");
    ESP_RETURN_ON_FALSE(s->set_vflip(s, vflip) == 0, ESP_FAIL, TAG, "vflip");
    return ESP_OK;
}

esp_err_t kcam_read_reg(uint8_t reg, uint8_t *value)
{
    ESP_RETURN_ON_FALSE(s_ready, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    sensor_t *s = esp_camera_sensor_get();
    ESP_RETURN_ON_FALSE(s && s->get_reg, ESP_ERR_NOT_SUPPORTED, TAG, "no register access");
    const int v = s->get_reg(s, reg, 0xFF);
    ESP_RETURN_ON_FALSE(v >= 0, ESP_FAIL, TAG, "read failed");
    *value = (uint8_t)v;
    return ESP_OK;
}

esp_err_t kcam_write_reg(uint8_t reg, uint8_t value)
{
    ESP_RETURN_ON_FALSE(s_ready, ESP_ERR_INVALID_STATE, TAG, "not initialised");
    sensor_t *s = esp_camera_sensor_get();
    ESP_RETURN_ON_FALSE(s && s->set_reg, ESP_ERR_NOT_SUPPORTED, TAG, "no register access");
    ESP_RETURN_ON_FALSE(s->set_reg(s, reg, 0xFF, value) == 0, ESP_FAIL, TAG, "write failed");
    return ESP_OK;
}

/* ---------- probe: find out why the sensor does not answer ---------- */

static bool probe_read(i2c_master_bus_handle_t bus, uint8_t addr, const uint8_t *reg, size_t reg_len, uint8_t *value)
{
    const i2c_device_config_t dev_cfg = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = addr, .scl_speed_hz = 100000 };
    i2c_master_dev_handle_t dev;
    if (i2c_master_bus_add_device(bus, &dev_cfg, &dev) != ESP_OK) {
        return false;
    }
    const bool ok = i2c_master_transmit_receive(dev, reg, reg_len, value, 1, 100) == ESP_OK;
    i2c_master_bus_rm_device(dev);
    return ok;
}

static void probe_print_id(i2c_master_bus_handle_t bus, uint8_t addr)
{
    /* where the sensor families keep their product id */
    static const struct { const char *family; uint8_t reg[2]; uint8_t reg_len; } IDS[] = {
        { "GalaxyCore F0/F1", { 0xF0, 0x00 }, 1 },
        { "OmniVision 0A/0B", { 0x0A, 0x00 }, 1 },
        { "OmniVision 300A/300B", { 0x30, 0x0A }, 2 },
    };
    printf("  0x%02X answers:", addr);
    uint16_t gc_id = 0;
    for (size_t i = 0; i < sizeof(IDS) / sizeof(IDS[0]); i++) {
        uint8_t reg[2] = { IDS[i].reg[0], IDS[i].reg[1] }, hi = 0, lo = 0;
        bool ok = probe_read(bus, addr, reg, IDS[i].reg_len, &hi);
        reg[IDS[i].reg_len - 1]++;
        ok = ok && probe_read(bus, addr, reg, IDS[i].reg_len, &lo);
        if (ok) {
            printf("  %s = 0x%02X%02X", IDS[i].family, hi, lo);
            if (i == 0) {
                gc_id = (uint16_t)(hi << 8 | lo);
            }
        }
    }
    printf("%s\n", gc_id == 0x2145 ? "   -> GC2145, the expected sensor" : "");
}

esp_err_t kcam_probe(void)
{
    if (s_ready) {
        printf("the camera is initialised, sensor PID 0x%04X: nothing to probe\n", s_pid);
        return ESP_OK;
    }
    /* With a weak pull-down, a line only reads high when the board's pull-up to 2.8 V works. */
    const gpio_num_t lines[2] = { BOARD_CAM_SDA, BOARD_CAM_SCL };
    int level[2];
    for (int i = 0; i < 2; i++) {
        gpio_reset_pin(lines[i]);
        gpio_set_direction(lines[i], GPIO_MODE_INPUT);
        gpio_set_pull_mode(lines[i], GPIO_PULLDOWN_ONLY);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
    for (int i = 0; i < 2; i++) {
        level[i] = gpio_get_level(lines[i]);
        gpio_set_pull_mode(lines[i], GPIO_FLOATING);
    }
    printf("SCCB lines idle: SDA (GPIO%d) %s, SCL (GPIO%d) %s\n", BOARD_CAM_SDA, level[0] ? "high" : "LOW",
           BOARD_CAM_SCL, level[1] ? "high" : "LOW");
    if (!level[0] || !level[1]) {
        printf("  a line that idles low has no pull-up: the 2.8 V camera supply is missing, or the line is shorted\n");
    }

    /* the sensor only answers while it gets its clock */
    const ledc_timer_config_t timer = {
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .duty_resolution = LEDC_TIMER_1_BIT,
        .timer_num = BOARD_LEDC_TIMER_CAM,
        .freq_hz = CONFIG_KERO_CAM_XCLK_MHZ * 1000 * 1000,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_RETURN_ON_ERROR(ledc_timer_config(&timer), TAG, "XCLK timer");
    const ledc_channel_config_t channel = {
        .gpio_num = BOARD_CAM_XCLK,
        .speed_mode = LEDC_LOW_SPEED_MODE,
        .channel = BOARD_LEDC_CH_CAM,
        .timer_sel = BOARD_LEDC_TIMER_CAM,
        .duty = 1,
    };
    ESP_RETURN_ON_ERROR(ledc_channel_config(&channel), TAG, "XCLK channel");
    vTaskDelay(pdMS_TO_TICKS(30));

    const i2c_master_bus_config_t bus_cfg = {
        .i2c_port = BOARD_CAM_SCCB_PORT,
        .sda_io_num = BOARD_CAM_SDA,
        .scl_io_num = BOARD_CAM_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus;
    esp_err_t err = i2c_new_master_bus(&bus_cfg, &bus);
    if (err == ESP_OK) {
        int found = 0;
        for (uint8_t addr = 0x08; addr < 0x78; addr++) {
            if (i2c_master_probe(bus, addr, 20) == ESP_OK) {
                found++;
                probe_print_id(bus, addr);
            }
        }
        if (found == 0) {
            printf("no device answers on the SCCB bus (XCLK %d MHz on GPIO%d was running)\n", CONFIG_KERO_CAM_XCLK_MHZ, BOARD_CAM_XCLK);
            printf("  check: the camera cable is fully in and the right way round, 2.8 V and 1.8 V at the connector\n");
        } else {
            printf("%d device(s). If the GC2145 is there, run \"init camera\"\n", found);
        }
        i2c_del_master_bus(bus);
    } else {
        printf("could not open I2C port %d: %s\n", BOARD_CAM_SCCB_PORT, esp_err_to_name(err));
    }
    ledc_stop(LEDC_LOW_SPEED_MODE, BOARD_LEDC_CH_CAM, 0);
    return err;
}
