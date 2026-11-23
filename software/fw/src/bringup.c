/** ========================================================================
 *
 * @file bringup.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "bringup.h"

/* Defines ================================================================== */

enum
{
  START_TIMEOUT_MS  = 1000,
  SETTLE_MS         = 80,
  TOLERANCE_PERCENT = 5,
};

/* Macros =================================================================== */

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static bool overvoltage(uint16_t nominal, uint16_t measured)
{
  return (uint32_t)measured * 100 >
         (uint32_t)nominal * (100 + TOLERANCE_PERCENT);
}

static bool voltage_in_range(uint16_t nominal, uint16_t measured)
{
  return (uint32_t)measured * 100 >=
               (uint32_t)nominal * (100 - TOLERANCE_PERCENT) &&
         !overvoltage(nominal, measured);
}

/* Shared functions ========================================================= */

void bringup_init(struct bringup_ctx_s * ctx)
{
  *ctx = (struct bringup_ctx_s){0};
  for (uint8_t i = 0; i < BRINGUP_RAIL_COUNT; ++i)
  {
    ctx->state[i] = RAIL_STATE_OFF;
  }
}

enum rail_state_e bringup_get_rail_state(
      const struct bringup_ctx_s * ctx, uint8_t rail)
{
  return ctx->state[rail];
}

void bringup_step(struct bringup_ctx_s * ctx, uint32_t now, bool board_ready,
      const uint16_t             nominal_mv[BRINGUP_RAIL_COUNT],
      const struct rail_sample_s samples[BRINGUP_RAIL_COUNT])
{
  for (uint8_t i = 0; i < BRINGUP_RAIL_COUNT; ++i)
  {
    if (ctx->state[i] == RAIL_STATE_ON && board_ready &&
          (samples[i].fault || !samples[i].power_good ||
                !samples[i].measurement_valid ||
                !voltage_in_range(nominal_mv[i], samples[i].millivolts)))
    {
      ctx->state[i] = RAIL_STATE_FAULT;
    }
    if (!board_ready && ctx->state[i] != RAIL_STATE_FAULT)
    {
      ctx->state[i] = RAIL_STATE_OFF;
    }
  }

  if (!board_ready)
  {
    ctx->next_rail = 0;
    return;
  }

  uint8_t rail = ctx->next_rail;
  if (rail == BRINGUP_RAIL_COUNT)
  {
    return;
  }

  enum rail_state_e *          state   = &ctx->state[rail];
  const struct rail_sample_s * sample  = &samples[rail];
  uint32_t                     elapsed = now - ctx->state_since_ms;
  switch (*state)
  {
  case RAIL_STATE_OFF:
    *state              = RAIL_STATE_WAIT_PG;
    ctx->state_since_ms = now;
    break;
  case RAIL_STATE_WAIT_PG:
    if (sample->measurement_valid &&
          overvoltage(nominal_mv[rail], sample->millivolts))
    {
      *state = RAIL_STATE_FAULT;
    }
    else if (sample->power_good && !sample->fault && sample->measurement_valid)
    {
      *state              = RAIL_STATE_STARTING;
      ctx->state_since_ms = now;
    }
    else if (elapsed >= START_TIMEOUT_MS)
    {
      *state = RAIL_STATE_FAULT;
    }
    break;
  case RAIL_STATE_STARTING:
    if (sample->fault || !sample->power_good || !sample->measurement_valid ||
          overvoltage(nominal_mv[rail], sample->millivolts))
    {
      *state = RAIL_STATE_FAULT;
    }
    else if (elapsed >= SETTLE_MS &&
             voltage_in_range(nominal_mv[rail], sample->millivolts))
    {
      *state = RAIL_STATE_ON;
    }
    else if (elapsed >= START_TIMEOUT_MS)
    {
      *state = RAIL_STATE_FAULT;
    }
    break;
  case RAIL_STATE_UNINITIALIZED:
  case RAIL_STATE_MAX:
    *state = RAIL_STATE_FAULT;
    break;
  case RAIL_STATE_ON:
  case RAIL_STATE_FAULT:
    ++ctx->next_rail;
    break;
  }
}
