/** ========================================================================
 *
 * @file mcu_adc.c
 *
 *  ======================================================================== */

/* Includes ================================================================= */

#include "mcu_adc.h"

#include "board.h"
#include "main.h"

#include <stm32c0xx_ll_adc.h>

/* Defines ================================================================== */

enum
{
  ADC_TIMEOUT_MS    = 3,
  TS_SLOPE_UV_PER_C = 2530
};

/* Macros =================================================================== */

/* Types ==================================================================== */

/* Variables ================================================================ */

/* Prototypes =============================================================== */

/* Static functions ========================================================= */

static bool wait_for_adc(uint32_t flag)
{
  uint32_t start = board_millis();
  while ((ADC1->ISR & flag) == 0)
  {
    if (board_millis() - start >= ADC_TIMEOUT_MS)
    {
      return false;
    }
  }
  return true;
}

static bool read_channel(uint32_t channel, uint16_t * value)
{
  LL_ADC_ClearFlag_CCRDY(ADC1);
  LL_ADC_REG_SetSequencerChannels(ADC1, channel);
  if (!wait_for_adc(ADC_ISR_CCRDY))
  {
    return false;
  }
  LL_ADC_ClearFlag_EOC(ADC1);
  LL_ADC_REG_StartConversion(ADC1);
  if (!wait_for_adc(ADC_ISR_EOC))
  {
    return false;
  }
  *value = LL_ADC_REG_ReadConversionData12(ADC1);
  return true;
}

/* Shared functions ========================================================= */

bool mcu_adc_init(void)
{
  LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_ADC);
  LL_ADC_SetClock(ADC1, LL_ADC_CLOCK_SYNC_PCLK_DIV2);
  LL_ADC_SetSamplingTimeCommonChannels(
        ADC1, LL_ADC_SAMPLINGTIME_COMMON_1, LL_ADC_SAMPLINGTIME_160CYCLES_5);
  LL_ADC_SetCommonPathInternalCh(__LL_ADC_COMMON_INSTANCE(ADC1),
        LL_ADC_PATH_INTERNAL_VREFINT | LL_ADC_PATH_INTERNAL_TEMPSENSOR);
  LL_ADC_EnableInternalRegulator(ADC1);

  /* Two ticks guarantee at least one millisecond of regulator and sensor
   * settling. */
  uint32_t start = board_millis();
  while (board_millis() - start < 2)
  {
  }

  LL_ADC_StartCalibration(ADC1);
  start = board_millis();
  while (LL_ADC_IsCalibrationOnGoing(ADC1))
  {
    if (board_millis() - start >= ADC_TIMEOUT_MS)
    {
      return false;
    }
  }
  start = board_millis();
  while (board_millis() - start < 2)
  {
  }
  LL_ADC_ClearFlag_ADRDY(ADC1);
  LL_ADC_Enable(ADC1);
  return wait_for_adc(ADC_ISR_ADRDY);
}

bool mcu_adc_read(uint16_t * vdd_mv, int16_t * die_temp_c)
{
  uint16_t vref_raw;
  uint16_t temp_raw;
  if (!read_channel(LL_ADC_CHANNEL_VREFINT, &vref_raw) || vref_raw == 0 ||
        !read_channel(LL_ADC_CHANNEL_TEMPSENSOR, &temp_raw))
  {
    return false;
  }
  uint32_t supply =
        __LL_ADC_CALC_VREFANALOG_VOLTAGE(vref_raw, LL_ADC_RESOLUTION_12B);
  if (supply < 2000 || supply > 3600)
  {
    return false;
  }
  int32_t measured_uv = (int32_t)((uint64_t)supply * temp_raw * 1000u / 4096u);
  int32_t calibrated_uv = (int32_t)((uint64_t)TEMPSENSOR_CAL_VREFANALOG *
                                    *TEMPSENSOR_CAL1_ADDR * 1000u / 4096u);
  *vdd_mv               = (uint16_t)supply;
  *die_temp_c           = (int16_t)(TEMPSENSOR_CAL1_TEMP +
                          (measured_uv - calibrated_uv) / TS_SLOPE_UV_PER_C);
  return true;
}
