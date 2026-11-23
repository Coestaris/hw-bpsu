/** ========================================================================
 *
 * @file board.h
 *
 *  ======================================================================== */

#pragma once

/* Includes ================================================================= */

#include "bringup.h"
#include "drivers/hdc1080.h"
#include "drivers/tps25730.h"

#ifdef __cplusplus
extern "C"
{
#endif

/* Defines ================================================================== */

/* Macros =================================================================== */

/* Types ==================================================================== */

struct board_diagnostics_s
{
  uint32_t                   reset_flags;
  uint32_t                   uptime_ms;
  bool                       charger_inhibited;
  bool                       pd_input;
  bool                       input_fault;
  bool                       pd_contract_valid;
  bool                       environment_valid;
  bool                       mcu_adc_valid;
  struct tps25730_contract_s pd_contract;
  struct hdc1080_sample_s    environment;
  uint16_t                   vdd_mv;
  int16_t                    die_temp_c;
  enum rail_state_e          rail_state[BRINGUP_RAIL_COUNT];
  struct rail_sample_s       rail_sample[BRINGUP_RAIL_COUNT];
  int16_t                    rail_current_ma[BRINGUP_RAIL_COUNT];
};

/* Variables ================================================================ */

/* Read with SWD during bench bring-up. */
extern volatile struct board_diagnostics_s board_diagnostics;

/* Prototypes =============================================================== */

void     board_init(void);
void     board_step(void);
void     board_tick(void);
uint32_t board_millis(void);

#ifdef __cplusplus
}
#endif
