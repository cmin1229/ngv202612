/**
  ******************************************************************************
  * @file    FreeRTOSConfig.h
  * @brief   FreeRTOS kernel configuration for NUCLEO-G0B1RE (Cortex-M0+, 64 MHz)
  *
  *          Kernel : FreeRTOS-Kernel V10.6.2 (MIT license, Middlewares/FreeRTOS)
  *          Port   : GCC / ARM_CM0
  *          Heap   : heap_4.c (configTOTAL_HEAP_SIZE bytes in .bss)
  ******************************************************************************
  */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/* SystemCoreClock is only needed by the C sources, not by assembler files. */
#if defined(__ICCARM__) || defined(__CC_ARM) || defined(__GNUC__)
  #include <stdint.h>
  extern uint32_t SystemCoreClock;
  void Error_Handler(void);
#endif

/*------------------------------- Scheduler --------------------------------*/
#define configUSE_PREEMPTION                     1   /* higher-priority ready task runs at once */
#define configUSE_TIME_SLICING                   1   /* equal-priority tasks share CPU every tick */
#define configCPU_CLOCK_HZ                       ( SystemCoreClock )   /* 64 MHz */
#define configTICK_RATE_HZ                       ( ( TickType_t ) 1000 ) /* 1 tick = 1 ms */
#define configMAX_PRIORITIES                     ( 5 )
#define configMINIMAL_STACK_SIZE                 ( ( uint16_t ) 128 )   /* words (= 512 bytes) */
#define configMAX_TASK_NAME_LEN                  ( 16 )
#define configUSE_16_BIT_TICKS                   0
#define configIDLE_SHOULD_YIELD                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION  0   /* not available on Cortex-M0+ */

/*------------------------------- Memory -----------------------------------*/
#define configSUPPORT_DYNAMIC_ALLOCATION         1
#define configSUPPORT_STATIC_ALLOCATION          0
#define configTOTAL_HEAP_SIZE                    ( ( size_t ) ( 10 * 1024 ) )

/*------------------------------- Features ---------------------------------*/
#define configUSE_MUTEXES                        1
#define configUSE_RECURSIVE_MUTEXES              0
#define configUSE_COUNTING_SEMAPHORES            1
#define configQUEUE_REGISTRY_SIZE                8   /* names visible in the debugger */
#define configUSE_TIMERS                         0
#define configUSE_CO_ROUTINES                    0
#define configUSE_TASK_NOTIFICATIONS             1

/*------------------------------- Hooks / debug ----------------------------*/
#define configUSE_IDLE_HOOK                      0
#define configUSE_TICK_HOOK                      0
#define configCHECK_FOR_STACK_OVERFLOW           2   /* calls vApplicationStackOverflowHook() */
#define configUSE_MALLOC_FAILED_HOOK             1   /* calls vApplicationMallocFailedHook() */
#define configUSE_TRACE_FACILITY                 1
#define configRECORD_STACK_HIGH_ADDRESS          1

/* Stop in Error_Handler() if a kernel assertion fails. */
#define configASSERT( x )  if( ( x ) == 0 ) { taskDISABLE_INTERRUPTS(); Error_Handler(); }

/*------------------------------- API functions to include -----------------*/
#define INCLUDE_vTaskPrioritySet                 1
#define INCLUDE_uxTaskPriorityGet                1
#define INCLUDE_vTaskDelete                      1
#define INCLUDE_vTaskSuspend                     1
#define INCLUDE_vTaskDelay                       1
#define INCLUDE_vTaskDelayUntil                  1
#define INCLUDE_xTaskGetSchedulerState           1   /* used by SysTick_Handler */
#define INCLUDE_uxTaskGetStackHighWaterMark      1
#define INCLUDE_xTaskGetCurrentTaskHandle        1

/*------------------------------- Cortex-M0+ interrupt mapping -------------*/
/* The CM0 port disables all interrupts in critical sections, so no
   configMAX_SYSCALL_INTERRUPT_PRIORITY is needed. Kernel interrupts
   (PendSV, SysTick) run at the lowest priority. */
#define configKERNEL_INTERRUPT_PRIORITY          255

/* Route the core exceptions to the FreeRTOS port.
   SVC_Handler and PendSV_Handler are therefore NOT defined in stm32g0xx_it.c.
   SysTick_Handler stays in stm32g0xx_it.c because HAL also needs the 1 ms tick. */
#define vPortSVCHandler     SVC_Handler
#define xPortPendSVHandler  PendSV_Handler

#endif /* FREERTOS_CONFIG_H */
