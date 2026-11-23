/** ========================================================================
 *
 * @file ina226.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "ina226.h"

#include "i2c_bus.h"

/* Defines ================================================================== */

enum
{
  INA226_MANUFACTURER_ID = 0x5449,
  INA226_DIE_ID          = 0x2260,
  INA226_DIE_ID_MASK     = 0xfff0,

  INA226_CONFIG_RESERVED        = 1u << 14,
  INA226_CONFIG_VBUS_CT_SHIFT   = 6,
  INA226_CONFIG_VSHUNT_CT_SHIFT = 3,
  INA226_MASK_CONVERSION_READY  = 1u << 3,
  INA226_MASK_MATH_OVERFLOW     = 1u << 2,
  INA226_BUS_VOLTAGE_RESERVED   = 1u << 15,
};

enum ina226_conversion_time_e
{
  INA226_CONVERSION_TIME_1100_US = 4,
};

enum ina226_mode_e
{
  INA226_MODE_CONTINUOUS_SHUNT_AND_BUS = 7,
};

/* Macros =================================================================== */

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static bool read_word(
      const struct ina226_s * dev, enum ina226_register_e reg, uint16_t * value)
{
  uint8_t tx = (uint8_t)reg;
  uint8_t data[2];
  if (!i2c_bus_transfer((uint8_t)dev->address, &tx, 1, data, sizeof(data)))
  {
    return false;
  }
  *value = ((uint16_t)data[0] << 8) | data[1];
  return true;
}

static bool write_word(
      const struct ina226_s * dev, enum ina226_register_e reg, uint16_t value)
{
  const uint8_t tx[] = {(uint8_t)reg, (uint8_t)(value >> 8), (uint8_t)value};
  return i2c_bus_transfer((uint8_t)dev->address, tx, sizeof(tx), 0, 0);
}

/* Shared functions ========================================================= */

bool ina226_probe(const struct ina226_s * dev)
{
  uint16_t manufacturer;
  uint16_t die;
  return read_word(dev, INA226_REG_MANUFACTURER_ID, &manufacturer) &&
         manufacturer == INA226_MANUFACTURER_ID &&
         read_word(dev, INA226_REG_DIE_ID, &die) &&
         (die & INA226_DIE_ID_MASK) == INA226_DIE_ID;
}

bool ina226_configure(const struct ina226_s * dev)
{
  const uint16_t config =
        INA226_CONFIG_RESERVED |
        (INA226_CONVERSION_TIME_1100_US << INA226_CONFIG_VBUS_CT_SHIFT) |
        (INA226_CONVERSION_TIME_1100_US << INA226_CONFIG_VSHUNT_CT_SHIFT) |
        INA226_MODE_CONTINUOUS_SHUNT_AND_BUS;
  return ina226_probe(dev) &&
         write_word(dev, INA226_REG_CONFIGURATION, config) &&
         write_word(dev, INA226_REG_CALIBRATION, dev->calibration);
}

bool ina226_sample(
      const struct ina226_s * dev, uint16_t * millivolts, int16_t * current_raw)
{
  uint16_t       status;
  uint16_t       calibration;
  uint16_t       voltage;
  uint16_t       current;
  const uint16_t status_mask =
        INA226_MASK_CONVERSION_READY | INA226_MASK_MATH_OVERFLOW;

  if (!read_word(dev, INA226_REG_CALIBRATION, &calibration) ||
        calibration != dev->calibration ||
        !read_word(dev, INA226_REG_MASK_ENABLE, &status) ||
        (status & status_mask) != INA226_MASK_CONVERSION_READY ||
        !read_word(dev, INA226_REG_BUS_VOLTAGE, &voltage) ||
        (voltage & INA226_BUS_VOLTAGE_RESERVED) != 0 ||
        !read_word(dev, INA226_REG_CURRENT, &current))
  {
    return false;
  }
  *millivolts  = (uint16_t)((uint32_t)voltage * 5u / 4u);
  *current_raw = current <= INT16_MAX ? (int16_t)current
                                      : (int16_t)((int32_t)current - 65536);
  return true;
}
