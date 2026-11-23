/** ========================================================================
 *
 * @file bringup.h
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

enum
{
  BRINGUP_RAIL_COUNT = 3
};

/* Macros =================================================================== */

/* Types ==================================================================== */

enum rail_state_e
{
  RAIL_STATE_UNINITIALIZED,
  RAIL_STATE_OFF,
  RAIL_STATE_WAIT_PG,
  RAIL_STATE_STARTING,
  RAIL_STATE_ON,
  RAIL_STATE_FAULT,
  RAIL_STATE_MAX,
};

struct rail_sample_s
{
  bool     power_good;
  bool     fault;
  bool     measurement_valid;
  uint16_t millivolts;
};

/* Storage owned by the caller. Access state through bringup_get_rail_state().
 */
struct bringup_ctx_s
{
  enum rail_state_e state[BRINGUP_RAIL_COUNT];
  uint32_t          state_since_ms;
  uint8_t           next_rail;
};

/* Variables ================================================================ */

/* Prototypes =============================================================== */

void bringup_init(struct bringup_ctx_s * ctx);
void bringup_step(struct bringup_ctx_s * ctx, uint32_t now, bool board_ready,
      const uint16_t             nominal_mv[BRINGUP_RAIL_COUNT],
      const struct rail_sample_s samples[BRINGUP_RAIL_COUNT]);
enum rail_state_e bringup_get_rail_state(
      const struct bringup_ctx_s * ctx, uint8_t rail);

#ifdef __cplusplus
}
#endif
