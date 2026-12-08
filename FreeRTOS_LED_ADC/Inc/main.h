/**
  ******************************************************************************
  * @file    main.h
  * @brief   FreeRTOS_LED_ADC example for NUCLEO-G0B1RE
  ******************************************************************************
  */
#ifndef MAIN_H_
#define MAIN_H_

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32g0xx_hal.h"

/* LED1 = LD4 (green LED on the board) : PA5 (Arduino D13) */
#define LED1_Pin             GPIO_PIN_5
#define LED1_GPIO_Port       GPIOA

/* LED2 = external LED : PA6 (Arduino D12)  PA6 -> 330 ohm -> LED -> GND */
#define LED2_Pin             GPIO_PIN_6
#define LED2_GPIO_Port       GPIOA

/* CDS (light sensor) : PA1 = ADC1_IN1 (Arduino A1)
   3.3 V -- CDS -- PA1 -- 10 kohm -- GND  (brighter -> higher voltage) */
#define CDS_Pin              GPIO_PIN_1
#define CDS_GPIO_Port        GPIOA
#define CDS_ADC_CHANNEL      ADC_CHANNEL_1

/* USART2 = ST-LINK virtual COM port (PA2 TX, PA3 RX) */
#define VCP_TX_Pin           GPIO_PIN_2
#define VCP_RX_Pin           GPIO_PIN_3
#define VCP_GPIO_Port        GPIOA

extern UART_HandleTypeDef huart2;
extern ADC_HandleTypeDef  hadc1;

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif /* MAIN_H_ */
