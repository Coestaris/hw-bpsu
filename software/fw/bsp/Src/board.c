/** ========================================================================
 *
 * @file board.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "board.h"

#include "drivers/bq25730.h"
#include "drivers/ina226.h"
#include "main.h"
#include "mcu_adc.h"

#include <stm32c0xx_ll_iwdg.h>

/* Defines ================================================================== */

#if !defined(BPSU_AUX_OUTPUT_MV) ||                                            \
      (BPSU_AUX_OUTPUT_MV != 5000 && BPSU_AUX_OUTPUT_MV != 9000)
#error "Set BPSU_AUX_OUTPUT_MV to 5000 or 9000 for the fitted jumpers"
#endif

enum
{
  POLL_MS                   = 20,
  CHARGER_CHECK_MS          = 100,
  MCU_ADC_MS                = 1000,
  PD_CONTRACT_POLL_MS       = 250,
  ENVIRONMENT_POLL_MS       = 1000,
  ENVIRONMENT_CONVERSION_MS = 20,
  INA_CAL_2MOHM_1MA_PER_LSB = 2560,
};

/* Macros =================================================================== */

/* Types ==================================================================== */

struct gpio_pin_s
{
  GPIO_TypeDef * port;
  uint32_t       pin;
};

struct board_rail_s
{
  struct gpio_pin_s enable;
  struct gpio_pin_s power_good;
  struct gpio_pin_s fault;
  struct ina226_s   monitor;
};

/* Variables ================================================================ */

/* The Rev1 two-NMOS EN circuits are active high at the STM32 pins. */
static const struct board_rail_s rails[BRINGUP_RAIL_COUNT] = {
      {
            {MCU_EN_5V_GPIO_Port, MCU_EN_5V_Pin},
            {MCU_CONV5V_PG_GPIO_Port, MCU_CONV5V_PG_Pin},
            {MCU_5V_EFUSE_NFLT_GPIO_Port, MCU_5V_EFUSE_NFLT_Pin},
            {INA226_ADDR_VS_GND, INA_CAL_2MOHM_1MA_PER_LSB}, /* U14 */
      },
      {
            {MCU_EN_12V_GPIO_Port, MCU_EN_12V_Pin},
            {MCU_CONV12V_PG_GPIO_Port, MCU_CONV12V_PG_Pin},
            {MCU_12V_EFUSE_NFLT_GPIO_Port, MCU_12V_EFUSE_NFLT_Pin},
            {INA226_ADDR_GND_VS, INA_CAL_2MOHM_1MA_PER_LSB}, /* U12 */
      },
      {
            {MCU_EN_5_9V_GPIO_Port, MCU_EN_5_9V_Pin},
            {MCU_CONV5_9V_PG_GPIO_Port, MCU_CONV5_9V_PG_Pin},
            {MCU_5_9V_EFUSE_NFLT_GPIO_Port, MCU_5_9V_EFUSE_NFLT_Pin},
            {INA226_ADDR_VS_VS, INA_CAL_2MOHM_1MA_PER_LSB}, /* U13 */
      },
};
static const uint16_t nominal_mv[BRINGUP_RAIL_COUNT] = {
      5000, 12000, BPSU_AUX_OUTPUT_MV};

volatile struct board_diagnostics_s board_diagnostics;
static volatile uint32_t            ticks;
static struct bringup_ctx_s         bringup;
static uint32_t                     last_poll;
static uint32_t                     last_charger_check;
static uint32_t                     last_adc_sample;
static uint32_t                     last_pd_poll;
static uint32_t                     last_environment_poll;
static uint32_t                     environment_started;
static bool                         environment_ready;
static bool                         environment_pending;
static bool                         adc_ready;
static bool                         power_monitors_ready[BRINGUP_RAIL_COUNT];

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static void write_pin(struct gpio_pin_s pin, bool set)
{
  if (set)
  {
    LL_GPIO_SetOutputPin(pin.port, pin.pin);
  }
  else
  {
    LL_GPIO_ResetOutputPin(pin.port, pin.pin);
  }
}

static void poll_pd_contract(uint32_t now)
{
  if (!board_diagnostics.pd_input)
  {
    board_diagnostics.pd_contract_valid = false;
    last_pd_poll                        = now - PD_CONTRACT_POLL_MS;
    return;
  }
  if (now - last_pd_poll < PD_CONTRACT_POLL_MS)
  {
    return;
  }

  last_pd_poll = now;
  struct tps25730_contract_s contract;
  /* Rev1 straps ADCIN1 to decoded value 4 and ADCIN2 to 7. */
  board_diagnostics.pd_contract_valid =
        tps25730_read_contract(TPS25730_ADDR_ADCIN1_EVEN, &contract);
  if (board_diagnostics.pd_contract_valid)
  {
    board_diagnostics.pd_contract = contract;
  }
}

static void poll_environment(uint32_t now)
{
  if (environment_pending)
  {
    if (now - environment_started < ENVIRONMENT_CONVERSION_MS)
    {
      return;
    }
    environment_pending = false;
    struct hdc1080_sample_s sample;
    environment_ready                   = hdc1080_read_measurement(&sample);
    board_diagnostics.environment_valid = environment_ready;
    if (environment_ready)
    {
      board_diagnostics.environment = sample;
    }
    return;
  }
  if (now - last_environment_poll < ENVIRONMENT_POLL_MS)
  {
    return;
  }

  last_environment_poll = now;
  environment_ready     = environment_ready || hdc1080_configure();
  environment_pending   = environment_ready && hdc1080_start_measurement();
  if (environment_pending)
  {
    environment_started = board_millis();
  }
  else
  {
    environment_ready                   = false;
    board_diagnostics.environment_valid = false;
  }
}

/* Shared functions ========================================================= */

void board_tick(void)
{
  ++ticks;
}

uint32_t board_millis(void)
{
  return ticks;
}

void board_init(void)
{
  board_diagnostics.reset_flags = RCC->CSR2;
  LL_RCC_ClearResetFlags();
  LL_SYSTICK_EnableIT();

  LL_IWDG_Enable(IWDG);
  LL_IWDG_EnableWriteAccess(IWDG);
  LL_IWDG_SetPrescaler(IWDG, LL_IWDG_PRESCALER_32);
  LL_IWDG_SetReloadCounter(IWDG, 1999); /* Approximately 2 s at 32 kHz LSI. */
  while (!LL_IWDG_IsReady(IWDG))
  {
  }
  LL_IWDG_ReloadCounter(IWDG);

  bringup_init(&bringup);
  adc_ready             = mcu_adc_init();
  uint32_t now          = board_millis();
  last_poll             = now - POLL_MS;
  last_charger_check    = now - CHARGER_CHECK_MS;
  last_adc_sample       = now - MCU_ADC_MS;
  last_pd_poll          = now - PD_CONTRACT_POLL_MS;
  last_environment_poll = now;
}

void board_step(void)
{
  uint32_t now = board_millis();
  if (now - last_poll < POLL_MS)
  {
    return;
  }
  last_poll                   = now;
  board_diagnostics.uptime_ms = now;

  if (now - last_charger_check >= CHARGER_CHECK_MS)
  {
    last_charger_check                  = now;
    board_diagnostics.charger_inhibited = board_diagnostics.charger_inhibited
                                                ? bq25730_charge_is_inhibited()
                                                : bq25730_inhibit_charge();
  }

  struct rail_sample_s samples[BRINGUP_RAIL_COUNT] = {0};
  for (uint8_t i = 0; i < BRINGUP_RAIL_COUNT; ++i)
  {
    const struct board_rail_s * rail = &rails[i];
    samples[i].power_good =
          LL_GPIO_IsInputPinSet(rail->power_good.port, rail->power_good.pin);
    samples[i].fault =
          !LL_GPIO_IsInputPinSet(rail->fault.port, rail->fault.pin);
    int16_t milliamps = 0;
    if (power_monitors_ready[i])
    {
      samples[i].measurement_valid =
            ina226_sample(&rail->monitor, &samples[i].millivolts, &milliamps);
      power_monitors_ready[i] = samples[i].measurement_valid;
    }
    else
    {
      power_monitors_ready[i] = ina226_configure(&rail->monitor);
    }
    board_diagnostics.rail_sample[i]     = samples[i];
    board_diagnostics.rail_current_ma[i] = milliamps;
  }

  if (now - last_adc_sample >= MCU_ADC_MS)
  {
    last_adc_sample = now;
    uint16_t vdd;
    int16_t  temperature;
    board_diagnostics.mcu_adc_valid =
          adc_ready && mcu_adc_read(&vdd, &temperature);
    if (board_diagnostics.mcu_adc_valid)
    {
      board_diagnostics.vdd_mv     = vdd;
      board_diagnostics.die_temp_c = temperature;
    }
  }

  board_diagnostics.input_fault = !LL_GPIO_IsInputPinSet(
        MCU_INEFUSE_NFLT_GPIO_Port, MCU_INEFUSE_NFLT_Pin);
  board_diagnostics.pd_input =
        !board_diagnostics.input_fault &&
        LL_GPIO_IsInputPinSet(MCU_UPS_CHRG_OK_GPIO_Port, MCU_UPS_CHRG_OK_Pin);

  bringup_step(&bringup, now, board_diagnostics.charger_inhibited, nominal_mv,
        samples);
  bool fault =
        !board_diagnostics.charger_inhibited || board_diagnostics.input_fault;
  for (uint8_t i = 0; i < BRINGUP_RAIL_COUNT; ++i)
  {
    enum rail_state_e state = bringup_get_rail_state(&bringup, i);
    write_pin(rails[i].enable,
          state == RAIL_STATE_STARTING || state == RAIL_STATE_ON);
    board_diagnostics.rail_state[i] = state;
    fault                           = fault || state == RAIL_STATE_FAULT;
  }
  write_pin((struct gpio_pin_s){LED_PD_IN_GPIO_Port, LED_PD_IN_Pin},
        board_diagnostics.pd_input);
  write_pin((struct gpio_pin_s){LED_FAULT_GPIO_Port, LED_FAULT_Pin}, fault);
  poll_pd_contract(now);
  poll_environment(now);
  LL_IWDG_ReloadCounter(IWDG);
}
