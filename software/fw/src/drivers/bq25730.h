/** ========================================================================
 *
 * @file bq25730.h
 *
 *  ======================================================================== */

#pragma once

/* Includes ================================================================= */

#include <stdbool.h>

#ifdef __cplusplus
extern "C"
{
#endif

/* Defines ================================================================== */

enum
{
  BQ25730_I2C_ADDRESS = 0x6b
};

/* Macros =================================================================== */

/* Types ==================================================================== */

enum bq25730_command_e
{
  BQ25730_CMD_CHARGE_OPTION0  = 0x00,
  BQ25730_CMD_CHARGE_CURRENT  = 0x02,
  BQ25730_CMD_MANUFACTURER_ID = 0x2e,
  BQ25730_CMD_DEVICE_ID       = 0x2f,
};

/* Variables ================================================================ */

/* Prototypes =============================================================== */

bool bq25730_probe(void);
bool bq25730_inhibit_charge(void);
/* True means both the inhibit flag and zero charge current were read back. */
bool bq25730_charge_is_inhibited(void);

#ifdef __cplusplus
}
#endif
