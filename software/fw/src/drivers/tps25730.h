/** ========================================================================
 *
 * @file tps25730.h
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

/* Macros =================================================================== */

/* Types ==================================================================== */

enum tps25730_address_e
{
  TPS25730_ADDR_ADCIN1_EVEN = 0x20,
  TPS25730_ADDR_ADCIN1_ODD  = 0x21,
};

enum tps25730_register_e
{
  TPS25730_REG_RX_SINK_CAPS        = 0x31,
  TPS25730_REG_TX_SINK_CAPS        = 0x33,
  TPS25730_REG_ACTIVE_CONTRACT_PDO = 0x34,
  TPS25730_REG_ACTIVE_CONTRACT_RDO = 0x35,
};

struct tps25730_contract_s
{
  uint32_t pdo;
  uint32_t rdo;
  uint16_t first_pdo_control_bits;
};

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* False when there is no active contract or the transfer fails. */
bool tps25730_read_contract(
      enum tps25730_address_e address, struct tps25730_contract_s * contract);

#ifdef __cplusplus
}
#endif
