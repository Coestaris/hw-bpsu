/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/

#include "stm32c0xx_ll_i2c.h"
#include "stm32c0xx_ll_rcc.h"
#include "stm32c0xx_ll_bus.h"
#include "stm32c0xx_ll_system.h"
#include "stm32c0xx_ll_exti.h"
#include "stm32c0xx_ll_cortex.h"
#include "stm32c0xx_ll_utils.h"
#include "stm32c0xx_ll_pwr.h"
#include "stm32c0xx_ll_dma.h"
#include "stm32c0xx_ll_gpio.h"

#if defined(USE_FULL_ASSERT)
#include "stm32_assert.h"
#endif /* USE_FULL_ASSERT */

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define ISO_IN_I2C_SDA_Pin LL_GPIO_PIN_9
#define ISO_IN_I2C_SDA_GPIO_Port GPIOB
#define MCU_12V_EFUSE_NFLT_Pin LL_GPIO_PIN_14
#define MCU_12V_EFUSE_NFLT_GPIO_Port GPIOC
#define MCU_EN_12V_Pin LL_GPIO_PIN_15
#define MCU_EN_12V_GPIO_Port GPIOC
#define MCU_CONV5V_PG_Pin LL_GPIO_PIN_0
#define MCU_CONV5V_PG_GPIO_Port GPIOA
#define MCU_5_9V_EFUSE_NFLT_Pin LL_GPIO_PIN_1
#define MCU_5_9V_EFUSE_NFLT_GPIO_Port GPIOA
#define MCU_EN_5V_Pin LL_GPIO_PIN_2
#define MCU_EN_5V_GPIO_Port GPIOA
#define MCU_5V_EFUSE_NFLT_Pin LL_GPIO_PIN_3
#define MCU_5V_EFUSE_NFLT_GPIO_Port GPIOA
#define MCU_EN_5_9V_Pin LL_GPIO_PIN_4
#define MCU_EN_5_9V_GPIO_Port GPIOA
#define LED_FAULT_Pin LL_GPIO_PIN_5
#define LED_FAULT_GPIO_Port GPIOA
#define MCU_I2C_SDA_Pin LL_GPIO_PIN_6
#define MCU_I2C_SDA_GPIO_Port GPIOA
#define MCU_I2C_SCL_Pin LL_GPIO_PIN_7
#define MCU_I2C_SCL_GPIO_Port GPIOA
#define LED_CHARGING_Pin LL_GPIO_PIN_0
#define LED_CHARGING_GPIO_Port GPIOB
#define LED_PD_IN_Pin LL_GPIO_PIN_1
#define LED_PD_IN_GPIO_Port GPIOB
#define MCU_SINK_FLT_Pin LL_GPIO_PIN_2
#define MCU_SINK_FLT_GPIO_Port GPIOB
#define MCU_INEFUSE_NFLT_Pin LL_GPIO_PIN_8
#define MCU_INEFUSE_NFLT_GPIO_Port GPIOA
#define MCU_SINK_PLUG_FLIP_Pin LL_GPIO_PIN_6
#define MCU_SINK_PLUG_FLIP_GPIO_Port GPIOC
#define MCU_SINK_DBG_ACC_Pin LL_GPIO_PIN_10
#define MCU_SINK_DBG_ACC_GPIO_Port GPIOA
#define ISO_IN_I2C_SCL_Pin LL_GPIO_PIN_9
#define ISO_IN_I2C_SCL_GPIO_Port GPIOA
#define MCU_SINK_CAP_MIS_Pin LL_GPIO_PIN_12
#define MCU_SINK_CAP_MIS_GPIO_Port GPIOA
#define MCU_SWDIO_Pin LL_GPIO_PIN_13
#define MCU_SWDIO_GPIO_Port GPIOA
#define MCU_SWCLK_Pin LL_GPIO_PIN_14
#define MCU_SWCLK_GPIO_Port GPIOA
#define MCU_SINK_PLUG_EVENT_Pin LL_GPIO_PIN_15
#define MCU_SINK_PLUG_EVENT_GPIO_Port GPIOA
#define MCU_SINK_SINK_EN_Pin LL_GPIO_PIN_4
#define MCU_SINK_SINK_EN_GPIO_Port GPIOB
#define MCU_UPS_CHRG_OK_Pin LL_GPIO_PIN_5
#define MCU_UPS_CHRG_OK_GPIO_Port GPIOB
#define MCU_UPS_PROCHOT_Pin LL_GPIO_PIN_6
#define MCU_UPS_PROCHOT_GPIO_Port GPIOB
#define MCU_CONV12V_PG_Pin LL_GPIO_PIN_7
#define MCU_CONV12V_PG_GPIO_Port GPIOB
#define MCU_CONV5_9V_PG_Pin LL_GPIO_PIN_8
#define MCU_CONV5_9V_PG_GPIO_Port GPIOB
#ifndef NVIC_PRIORITYGROUP_0
#define NVIC_PRIORITYGROUP_0         ((uint32_t)0x00000007) /*!< 0 bit  for pre-emption priority,
                                                                 4 bits for subpriority */
#define NVIC_PRIORITYGROUP_1         ((uint32_t)0x00000006) /*!< 1 bit  for pre-emption priority,
                                                                 3 bits for subpriority */
#define NVIC_PRIORITYGROUP_2         ((uint32_t)0x00000005) /*!< 2 bits for pre-emption priority,
                                                                 2 bits for subpriority */
#define NVIC_PRIORITYGROUP_3         ((uint32_t)0x00000004) /*!< 3 bits for pre-emption priority,
                                                                 1 bit  for subpriority */
#define NVIC_PRIORITYGROUP_4         ((uint32_t)0x00000003) /*!< 4 bits for pre-emption priority,
                                                                 0 bit  for subpriority */
#endif

/* USER CODE BEGIN Private defines */

/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
