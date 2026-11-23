/** ========================================================================
 *
 * @file ina226.h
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

/* The two suffixes give the A1 and A0 strap connections, in that order. */
/* Defines ================================================================== */

/* Macros =================================================================== */

/* Types ==================================================================== */

enum ina226_address_e
{
  INA226_ADDR_GND_GND = 0x40,
  INA226_ADDR_GND_VS  = 0x41,
  INA226_ADDR_GND_SDA = 0x42,
  INA226_ADDR_GND_SCL = 0x43,
  INA226_ADDR_VS_GND  = 0x44,
  INA226_ADDR_VS_VS   = 0x45,
  INA226_ADDR_VS_SDA  = 0x46,
  INA226_ADDR_VS_SCL  = 0x47,
  INA226_ADDR_SDA_GND = 0x48,
  INA226_ADDR_SDA_VS  = 0x49,
  INA226_ADDR_SDA_SDA = 0x4a,
  INA226_ADDR_SDA_SCL = 0x4b,
  INA226_ADDR_SCL_GND = 0x4c,
  INA226_ADDR_SCL_VS  = 0x4d,
  INA226_ADDR_SCL_SDA = 0x4e,
  INA226_ADDR_SCL_SCL = 0x4f,
};

enum ina226_register_e
{
  INA226_REG_CONFIGURATION   = 0x00,
  INA226_REG_SHUNT_VOLTAGE   = 0x01,
  INA226_REG_BUS_VOLTAGE     = 0x02,
  INA226_REG_POWER           = 0x03,
  INA226_REG_CURRENT         = 0x04,
  INA226_REG_CALIBRATION     = 0x05,
  INA226_REG_MASK_ENABLE     = 0x06,
  INA226_REG_ALERT_LIMIT     = 0x07,
  INA226_REG_MANUFACTURER_ID = 0xfe,
  INA226_REG_DIE_ID          = 0xff,
};

struct ina226_s
{
  enum ina226_address_e address;
  uint16_t              calibration;
};

/* Variables ================================================================ */

/* Prototypes =============================================================== */

bool ina226_probe(const struct ina226_s * dev);
bool ina226_configure(const struct ina226_s * dev);
/* Current is expressed in LSBs of the selected calibration. */
bool ina226_sample(const struct ina226_s * dev, uint16_t * millivolts,
      int16_t * current_raw);

#ifdef __cplusplus
}
#endif
