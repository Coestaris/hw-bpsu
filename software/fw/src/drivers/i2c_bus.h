/** ========================================================================
 *
 * @file i2c_bus.h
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

/* Prototypes =============================================================== */

/* The BSP provides one board-local bus. Use unshifted 7-bit addresses.
 * A zero length omits that phase. Two phases use a repeated START. */
bool i2c_bus_transfer(uint8_t address, const uint8_t * tx, uint8_t tx_size,
      uint8_t * rx, uint8_t rx_size);

#ifdef __cplusplus
}
#endif
