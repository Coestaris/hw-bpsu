/** ========================================================================
 *
 * @file tps25730.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "tps25730.h"

#include "i2c_bus.h"

/* Defines ================================================================== */

enum
{
  TPS25730_PDO_LENGTH               = 6,
  TPS25730_RDO_LENGTH               = 4,
  TPS25730_FIRST_PDO_CONTROL_MASK   = 0x03ff,
  TPS25730_RDO_OBJECT_POSITION_MASK = 7u << 28,
};

/* Buffer includes the byte count returned before the data by TPS25730. */
/* Macros =================================================================== */

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static bool read_block(enum tps25730_address_e address,
      enum tps25730_register_e reg, uint8_t * data, uint8_t length)
{
  uint8_t tx = (uint8_t)reg;
  return i2c_bus_transfer((uint8_t)address, &tx, 1, data, length + 1) &&
         data[0] == length;
}

static uint32_t read_le32(const uint8_t * data)
{
  return data[0] | ((uint32_t)data[1] << 8) | ((uint32_t)data[2] << 16) |
         ((uint32_t)data[3] << 24);
}

/* Shared functions ========================================================= */

bool tps25730_read_contract(
      enum tps25730_address_e address, struct tps25730_contract_s * contract)
{
  uint8_t pdo_data[TPS25730_PDO_LENGTH + 1];
  uint8_t rdo_data[TPS25730_RDO_LENGTH + 1];
  if (!read_block(address, TPS25730_REG_ACTIVE_CONTRACT_PDO, pdo_data,
            TPS25730_PDO_LENGTH) ||
        !read_block(address, TPS25730_REG_ACTIVE_CONTRACT_RDO, rdo_data,
              TPS25730_RDO_LENGTH))
  {
    return false;
  }

  uint32_t pdo = read_le32(&pdo_data[1]);
  uint32_t rdo = read_le32(&rdo_data[1]);
  if (pdo == 0 || (rdo & TPS25730_RDO_OBJECT_POSITION_MASK) == 0)
  {
    return false;
  }

  contract->pdo = pdo;
  contract->rdo = rdo;
  contract->first_pdo_control_bits =
        ((uint16_t)pdo_data[5] | ((uint16_t)pdo_data[6] << 8)) &
        TPS25730_FIRST_PDO_CONTROL_MASK;
  return true;
}
