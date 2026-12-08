/**
  ******************************************************************************
  * @file    stm32g0xx_it.c
  * @brief   Interrupt handlers for the FreeRTOS_PriorityInversion example
  *
  *  SVC_Handler and PendSV_Handler are provided by the FreeRTOS port
  *  (see the #defines at the end of FreeRTOSConfig.h), so they are not here.
  ******************************************************************************
  */
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

/* The port's tick handler (Middlewares/FreeRTOS/portable/GCC/ARM_CM0/port.c) */
extern void xPortSysTickHandler(void);

/******************************************************************************/
/*           Cortex-M0+ Processor Interruption and Exception Handlers         */
/******************************************************************************/
void NMI_Handler(void)
{
  while (1)
  {
  }
}

void HardFault_Handler(void)
{
  while (1)
  {
  }
}

/* SysTick (1 ms) is shared:
   - HAL_IncTick() keeps HAL_GetTick() working (UART timeouts, etc.)
   - xPortSysTickHandler() is the FreeRTOS tick, once the scheduler runs */
void SysTick_Handler(void)
{
  HAL_IncTick();
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
  {
    xPortSysTickHandler();
  }
}

/******************************************************************************/
/*                 STM32G0xx Peripheral Interrupt Handlers                    */
/******************************************************************************/

/* EXTI lines 2..3: external switch on PB3 */
void EXTI2_3_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(SW_Pin);       /* clears the flag, calls the callback */
}

/* EXTI lines 4..15: USER button B1 on PC13 (same function as the switch) */
void EXTI4_15_IRQHandler(void)
{
  HAL_GPIO_EXTI_IRQHandler(BUTTON_Pin);   /* clears the flag, calls the callback */
}
