/** ========================================================================
 *
 * @file hdc1080.h
 *
 *  ======================================================================== */

#pragma once

/* Includes ================================================================= */

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C"
{
#endif

/* Defines ================================================================== */

enum
{
  HDC1080_I2C_ADDRESS = 0x40
};

/* Macros =================================================================== */

/* Types ==================================================================== */

enum hdc1080_command_e
{
  HDC1080_CMD_TEMPERATURE     = 0x00,
  HDC1080_CMD_HUMIDITY        = 0x01,
  HDC1080_CMD_CONFIGURATION   = 0x02,
  HDC1080_CMD_SERIAL_ID_HIGH  = 0xfb,
  HDC1080_CMD_SERIAL_ID_MID   = 0xfc,
  HDC1080_CMD_SERIAL_ID_LOW   = 0xfd,
  HDC1080_CMD_MANUFACTURER_ID = 0xfe,
  HDC1080_CMD_DEVICE_ID       = 0xff,
};

struct hdc1080_sample_s
{
  int32_t  temperature_millicelsius;
  uint16_t humidity_permille;
  bool     low_supply;
};

/* Variables ================================================================ */

/* Prototypes =============================================================== */

bool hdc1080_probe(void);
bool hdc1080_configure(void);
bool hdc1080_start_measurement(void);
/* Read after the combined temperature and humidity conversion completes. */
bool hdc1080_read_measurement(struct hdc1080_sample_s * sample);

#ifdef __cplusplus
}
#endif
