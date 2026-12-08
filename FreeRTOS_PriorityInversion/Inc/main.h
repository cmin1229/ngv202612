/**
  ******************************************************************************
  * @file    main.h
  * @brief   FreeRTOS_PriorityInversion example for NUCLEO-G0B1RE
  ******************************************************************************
  */
#ifndef MAIN_H_
#define MAIN_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g0xx_hal.h"

/* LD4 (green LED): ON = priority inheritance ON (mutex) */
#define LED_Pin              GPIO_PIN_5
#define LED_GPIO_Port        GPIOA

/* External switch: PB3 (Arduino D3) -- switch -- GND, internal pull-up.
   Pressed = Low -> falling edge interrupt on EXTI line 3 */
#define SW_Pin               GPIO_PIN_3
#define SW_GPIO_Port         GPIOB
#define SW_EXTI_IRQn         EXTI2_3_IRQn

/* B1 (blue USER button, PC13) does the same as the switch (spare) */
#define BUTTON_Pin           GPIO_PIN_13
#define BUTTON_GPIO_Port     GPIOC
#define BUTTON_EXTI_IRQn     EXTI4_15_IRQn

/* USART2 = ST-LINK virtual COM port (PA2 TX, PA3 RX) */
#define VCP_TX_Pin           GPIO_PIN_2
#define VCP_RX_Pin           GPIO_PIN_3
#define VCP_GPIO_Port        GPIOA

extern UART_HandleTypeDef huart2;

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H_ */
