/** ========================================================================
 *
 * @file bq25730.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "bq25730.h"

#include "i2c_bus.h"

/* Defines ================================================================== */

enum
{
  BQ25730_MANUFACTURER_ID        = 0x40,
  BQ25730_DEVICE_ID              = 0xd5,
  BQ25730_OPTION0_CHARGE_INHIBIT = 1u << 0,
  BQ25730_OPTION0_LEARN_ENABLE   = 1u << 5,
};

/* Macros =================================================================== */

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static bool read_byte(enum bq25730_command_e command, uint8_t * value)
{
  uint8_t tx = (uint8_t)command;
  return i2c_bus_transfer(BQ25730_I2C_ADDRESS, &tx, 1, value, 1);
}

static bool read_word(enum bq25730_command_e command, uint16_t * value)
{
  uint8_t tx = (uint8_t)command;
  uint8_t data[2];
  if (!i2c_bus_transfer(BQ25730_I2C_ADDRESS, &tx, 1, data, sizeof(data)))
  {
    return false;
  }
  *value = data[0] | ((uint16_t)data[1] << 8);
  return true;
}

static bool write_word(enum bq25730_command_e command, uint16_t value)
{
  const uint8_t tx[] = {
        (uint8_t)command, (uint8_t)value, (uint8_t)(value >> 8)};
  return i2c_bus_transfer(BQ25730_I2C_ADDRESS, tx, sizeof(tx), 0, 0);
}

/* Shared functions ========================================================= */

bool bq25730_probe(void)
{
  uint8_t manufacturer;
  uint8_t device;
  return read_byte(BQ25730_CMD_MANUFACTURER_ID, &manufacturer) &&
         manufacturer == BQ25730_MANUFACTURER_ID &&
         read_byte(BQ25730_CMD_DEVICE_ID, &device) &&
         device == BQ25730_DEVICE_ID;
}

bool bq25730_inhibit_charge(void)
{
  uint16_t options;
  if (!bq25730_probe() || !read_word(BQ25730_CMD_CHARGE_OPTION0, &options))
  {
    return false;
  }

  /* Preserve the other options, including the hardware watchdog setting. */
  options |= BQ25730_OPTION0_CHARGE_INHIBIT;
  options &= ~BQ25730_OPTION0_LEARN_ENABLE;
  bool inhibited = write_word(BQ25730_CMD_CHARGE_OPTION0, options);
  bool zeroed    = write_word(BQ25730_CMD_CHARGE_CURRENT, 0);
  return inhibited && zeroed && bq25730_charge_is_inhibited();
}

bool bq25730_charge_is_inhibited(void)
{
  uint16_t options;
  uint16_t current;
  if (!read_word(BQ25730_CMD_CHARGE_OPTION0, &options) ||
        !read_word(BQ25730_CMD_CHARGE_CURRENT, &current))
  {
    return false;
  }
  const uint16_t mask =
        BQ25730_OPTION0_CHARGE_INHIBIT | BQ25730_OPTION0_LEARN_ENABLE;
  return (options & mask) == BQ25730_OPTION0_CHARGE_INHIBIT && current == 0;
}
