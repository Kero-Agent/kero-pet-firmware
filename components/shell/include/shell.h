/**
 * Debug shell on the USB Serial/JTAG port (the Type-C socket of the power board).
 *
 * Usage:
 *   shell_init();                  // creates the console, registers help / sys / log / reboot
 *   xxx_register_commands();       // every module adds its own commands
 *   shell_start();                 // prompt appears
 */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

esp_err_t shell_init(void);
esp_err_t shell_start(void);

/**
 * Send binary data to the PC as text, for commands that hand a recording or a
 * picture to the web console (docs/js/download.js reads it):
 *   DATA <len> <info>\n
 *   <base64, 76 characters per line>\n ...
 *   END\n
 * `info` describes the data, e.g. "320 240 rgb565be".
 */
void shell_send_data(const void *data, size_t len, const char *info);

#ifdef __cplusplus
}
#endif
