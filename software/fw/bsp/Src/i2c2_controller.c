/** ========================================================================
 *
 * @file i2c2_controller.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "drivers/i2c_bus.h"

#include "board.h"
#include "main.h"

/* Defines ================================================================== */

enum
{
  TRANSFER_TIMEOUT_MS = 5
};

/* Macros =================================================================== */

#define I2C2_ERRORS                                                            \
  (I2C_ISR_NACKF | I2C_ISR_BERR | I2C_ISR_ARLO | I2C_ISR_OVR | I2C_ISR_TIMEOUT)

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static bool wait_for(uint32_t flag, uint32_t started)
{
  do
  {
    uint32_t status = I2C2->ISR;
    if ((status & I2C2_ERRORS) != 0)
    {
      return false;
    }
    if ((status & flag) != 0)
    {
      return true;
    }
  } while (board_millis() - started < TRANSFER_TIMEOUT_MS);
  return false;
}

static bool abort_transfer(uint32_t started)
{
  if ((I2C2->ISR & (I2C_ISR_BUSY | I2C_ISR_ARLO)) == I2C_ISR_BUSY)
  {
    LL_I2C_GenerateStopCondition(I2C2);
    while (LL_I2C_IsActiveFlag_BUSY(I2C2) &&
           board_millis() - started < TRANSFER_TIMEOUT_MS)
    {
    }
  }
  LL_I2C_Disable(I2C2);
  (void)I2C2->CR1;
  LL_I2C_Enable(I2C2);
  return false;
}

static bool write_bytes(uint32_t target, const uint8_t * tx, uint8_t size,
      uint32_t end, uint32_t started)
{
  LL_I2C_HandleTransfer(I2C2, target, LL_I2C_ADDRSLAVE_7BIT, size, end,
        LL_I2C_GENERATE_START_WRITE);
  for (uint8_t i = 0; i < size; ++i)
  {
    if (!wait_for(I2C_ISR_TXIS, started))
    {
      return false;
    }
    LL_I2C_TransmitData8(I2C2, tx[i]);
  }

  return true;
}

static bool read_bytes(uint32_t target, uint8_t * rx, uint8_t size,
      uint32_t start, uint32_t started)
{
  LL_I2C_HandleTransfer(
        I2C2, target, LL_I2C_ADDRSLAVE_7BIT, size, LL_I2C_MODE_AUTOEND, start);
  for (uint8_t i = 0; i < size; ++i)
  {
    if (!wait_for(I2C_ISR_RXNE, started))
    {
      return false;
    }
    rx[i] = LL_I2C_ReceiveData8(I2C2);
  }
  return true;
}

/* Shared functions ========================================================= */

bool i2c_bus_transfer(uint8_t address, const uint8_t * tx, uint8_t tx_size,
      uint8_t * rx, uint8_t rx_size)
{
  if (address > 0x7f || (tx_size == 0 && rx_size == 0) ||
        (tx_size != 0 && !tx) || (rx_size != 0 && !rx))
  {
    return false;
  }
  uint32_t started = board_millis();
  if (LL_I2C_IsActiveFlag_BUSY(I2C2))
  {
    return abort_transfer(started);
  }

  uint32_t target = (uint32_t)address << 1;
  uint32_t end    = rx_size == 0 ? LL_I2C_MODE_AUTOEND : LL_I2C_MODE_SOFTEND;
  if (tx_size != 0 && (!write_bytes(target, tx, tx_size, end, started) ||
                            (rx_size != 0 && !wait_for(I2C_ISR_TC, started))))
  {
    return abort_transfer(started);
  }

  uint32_t start = tx_size == 0 ? LL_I2C_GENERATE_START_READ
                                : LL_I2C_GENERATE_RESTART_7BIT_READ;
  if ((rx_size != 0 && !read_bytes(target, rx, rx_size, start, started)) ||
        !wait_for(I2C_ISR_STOPF, started))
  {
    return abort_transfer(started);
  }
  LL_I2C_ClearFlag_STOP(I2C2);
  return true;
}
