/*
 * main.h
 *
 *  Created on: 2026. 12. 3.
 *      Author: minir
 */

#ifndef MAIN_H_
#define MAIN_H_




#ifdef __cplusplus
extern "C" {
#endif


/* Includes ------------------------------------------------------------------*/
#include "stm32g0xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
/* #include "stm32g0xx_nucleo.h"  -- BSP not used; Nucleo_32 BSP does not match NUCLEO-G0B1RE */
/* USER CODE END Includes */

/* Private defines -----------------------------------------------------------*/
#define LED_Pin        GPIO_PIN_5   /* LD4 (green) on NUCLEO-G0B1RE */
#define LED_GPIO_Port  GPIOA



/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);


#ifdef __cplusplus
}
#endif



#endif /* MAIN_H_ */
