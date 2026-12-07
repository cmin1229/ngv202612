/**
  ******************************************************************************
  * @file    main.h
  * @brief   FreeRTOS_LED_Button example for NUCLEO-G0B1RE
  ******************************************************************************
  */
#ifndef MAIN_H_
#define MAIN_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g0xx_hal.h"

/* LD4 (green LED) */
#define LED_Pin              GPIO_PIN_5
#define LED_GPIO_Port        GPIOA

/* B1 (blue USER button): pressed = Low */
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
