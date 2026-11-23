/** ========================================================================
 *
 * @file hdc1080.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "hdc1080.h"

#include "i2c_bus.h"

/* Defines ================================================================== */

enum
{
  HDC1080_MANUFACTURER_ID     = 0x5449,
  HDC1080_DEVICE_ID           = 0x1050,
  HDC1080_CONFIG_MEASURE_BOTH = 1u << 12,
  HDC1080_CONFIG_LOW_SUPPLY   = 1u << 11,
};

/* Macros =================================================================== */

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static uint16_t read_be16(const uint8_t * data)
{
  return ((uint16_t)data[0] << 8) | data[1];
}

static bool read_word(enum hdc1080_command_e command, uint16_t * value)
{
  uint8_t tx = (uint8_t)command;
  uint8_t data[2];
  if (!i2c_bus_transfer(HDC1080_I2C_ADDRESS, &tx, 1, data, sizeof(data)))
  {
    return false;
  }
  *value = read_be16(data);
  return true;
}

/* Shared functions ========================================================= */

bool hdc1080_probe(void)
{
  uint16_t manufacturer;
  uint16_t device;
  return read_word(HDC1080_CMD_MANUFACTURER_ID, &manufacturer) &&
         manufacturer == HDC1080_MANUFACTURER_ID &&
         read_word(HDC1080_CMD_DEVICE_ID, &device) &&
         device == HDC1080_DEVICE_ID;
}

bool hdc1080_configure(void)
{
  /* Select the combined measurement at 14-bit resolution with the heater off.
   */
  const uint8_t tx[] = {HDC1080_CMD_CONFIGURATION,
        HDC1080_CONFIG_MEASURE_BOTH >> 8, (uint8_t)HDC1080_CONFIG_MEASURE_BOTH};
  return hdc1080_probe() &&
         i2c_bus_transfer(HDC1080_I2C_ADDRESS, tx, sizeof(tx), 0, 0);
}

bool hdc1080_start_measurement(void)
{
  const uint8_t tx = HDC1080_CMD_TEMPERATURE;
  return i2c_bus_transfer(HDC1080_I2C_ADDRESS, &tx, 1, 0, 0);
}

bool hdc1080_read_measurement(struct hdc1080_sample_s * sample)
{
  uint8_t  data[4];
  uint16_t config;
  if (!i2c_bus_transfer(HDC1080_I2C_ADDRESS, 0, 0, data, sizeof(data)) ||
        !read_word(HDC1080_CMD_CONFIGURATION, &config))
  {
    return false;
  }
  sample->temperature_millicelsius =
        (int32_t)((uint64_t)read_be16(data) * 165000u / 65536u) - 40000;
  sample->humidity_permille =
        (uint16_t)((uint32_t)read_be16(&data[2]) * 1000u / 65536u);
  sample->low_supply = (config & HDC1080_CONFIG_LOW_SUPPLY) != 0;
  return true;
}
