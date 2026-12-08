/**
  ******************************************************************************
  * @file    stm32g0xx_it.c
  * @brief   Interrupt handlers for the FreeRTOS_LED_ADC example
  *
  *  SVC_Handler and PendSV_Handler are provided by the FreeRTOS port
  *  (see the #defines at the end of FreeRTOSConfig.h), so they are not here.
  *  The ADC is read by polling inside AdcTask, so no ADC interrupt is used.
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
   - HAL_IncTick() keeps HAL_GetTick() working (ADC / UART timeouts)
   - xPortSysTickHandler() is the FreeRTOS tick, once the scheduler runs */
void SysTick_Handler(void)
{
  HAL_IncTick();
  if (xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED)
  {
    xPortSysTickHandler();
  }
}
