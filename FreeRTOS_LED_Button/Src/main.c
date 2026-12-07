/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS basic example for NUCLEO-G0B1RE
  *
  *  Three tasks, one queue, one mutex, one interrupt:
  *
  *   +-----------+   xQueueSendFromISR   +-------------+
  *   | USER btn  | --------------------> | ButtonTask  |  (priority 3)
  *   | EXTI ISR  |    (press time)       |  waits on   |  -> changes LED period
  *   +-----------+                       |  the queue  |  -> prints a message
  *                                       +-------------+
  *   +-------------+                     +-------------+
  *   |  LedTask    |  (priority 2)       | MonitorTask |  (priority 1)
  *   | toggles LD4 |  vTaskDelay(period) | every 5 s:  |  prints uptime,
  *   +-------------+                     |  status     |  free heap, stacks
  *                                       +-------------+
  *   UART output (115200 8N1, ST-LINK virtual COM port) is protected by a mutex
  *   so that messages from two tasks never get mixed.
  ******************************************************************************
  */
#include "main.h"
#include <stdio.h>
#include <stdarg.h>

#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"

/* ------------------------------------------------------------------------- */
/* Settings                                                                  */
/* ------------------------------------------------------------------------- */
#define LED_TASK_PRIO        ( tskIDLE_PRIORITY + 2 )
#define BUTTON_TASK_PRIO     ( tskIDLE_PRIORITY + 3 )
#define MONITOR_TASK_PRIO    ( tskIDLE_PRIORITY + 1 )

#define LED_TASK_STACK       ( 128 )   /* words */
#define BUTTON_TASK_STACK    ( 256 )   /* words: printf needs more stack */
#define MONITOR_TASK_STACK   ( 256 )

#define DEBOUNCE_MS          ( 200 )
#define MONITOR_PERIOD_MS    ( 5000 )

static const uint32_t ledPeriods[] = { 500, 250, 100, 1000 };   /* ms */
#define NUM_PERIODS          ( sizeof(ledPeriods) / sizeof(ledPeriods[0]) )

/* ------------------------------------------------------------------------- */
/* Global objects                                                            */
/* ------------------------------------------------------------------------- */
UART_HandleTypeDef huart2;

static QueueHandle_t      xButtonQueue;     /* ISR -> ButtonTask (press tick) */
static SemaphoreHandle_t  xUartMutex;       /* protects printf               */
static TaskHandle_t       hLedTask, hButtonTask, hMonitorTask;

static volatile uint32_t  ledPeriodMs = 500;  /* written by ButtonTask, read by LedTask */
static volatile uint32_t  pressCount  = 0;

/* ------------------------------------------------------------------------- */
/* Prototypes                                                                */
/* ------------------------------------------------------------------------- */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void LedTask(void *argument);
static void ButtonTask(void *argument);
static void MonitorTask(void *argument);
static void log_printf(const char *fmt, ...);

/* ------------------------------------------------------------------------- */
int main(void)
{
  HAL_Init();                 /* SysTick 1 ms (shared with FreeRTOS, see stm32g0xx_it.c) */
  SystemClock_Config();       /* 64 MHz */
  MX_GPIO_Init();             /* LD4 output, USER button EXTI */
  MX_USART2_UART_Init();      /* 115200 8N1 */

  printf("\r\n=== FreeRTOS %s on NUCLEO-G0B1RE ===\r\n", tskKERNEL_VERSION_NUMBER);

  /* 1) Kernel objects */
  xButtonQueue = xQueueCreate(8, sizeof(TickType_t));
  xUartMutex   = xSemaphoreCreateMutex();
  configASSERT(xButtonQueue != NULL);
  configASSERT(xUartMutex != NULL);
  vQueueAddToRegistry(xButtonQueue, "BtnQ");
  vQueueAddToRegistry(xUartMutex, "UartMtx");

  /* 2) Tasks */
  configASSERT(xTaskCreate(LedTask,     "LED",     LED_TASK_STACK,     NULL, LED_TASK_PRIO,     &hLedTask)     == pdPASS);
  configASSERT(xTaskCreate(ButtonTask,  "Button",  BUTTON_TASK_STACK,  NULL, BUTTON_TASK_PRIO,  &hButtonTask)  == pdPASS);
  configASSERT(xTaskCreate(MonitorTask, "Monitor", MONITOR_TASK_STACK, NULL, MONITOR_TASK_PRIO, &hMonitorTask) == pdPASS);

  /* 3) Start the scheduler: from here on the tasks run; this call never returns */
  vTaskStartScheduler();

  /* Only reached if there was not enough heap for the idle task */
  Error_Handler();
}

/* ------------------------------------------------------------------------- */
/* Tasks                                                                     */
/* ------------------------------------------------------------------------- */

/* Toggles LD4. vTaskDelay() blocks this task, so the CPU is free for others. */
static void LedTask(void *argument)
{
  (void)argument;
  for (;;)
  {
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    vTaskDelay(pdMS_TO_TICKS(ledPeriodMs));
  }
}

/* Sleeps until the button ISR sends a message, then changes the LED speed. */
static void ButtonTask(void *argument)
{
  (void)argument;
  TickType_t pressTick;
  TickType_t lastTick = 0;
  uint32_t   index = 0;

  for (;;)
  {
    /* Blocked (0 % CPU) until something is in the queue */
    if (xQueueReceive(xButtonQueue, &pressTick, portMAX_DELAY) == pdPASS)
    {
      if ((pressTick - lastTick) < pdMS_TO_TICKS(DEBOUNCE_MS))
      {
        continue;                       /* contact bounce: ignore */
      }
      lastTick = pressTick;

      index = (index + 1U) % NUM_PERIODS;
      ledPeriodMs = ledPeriods[index];
      pressCount++;

      log_printf("[%7lu ms] Button #%lu -> LED period %lu ms\r\n",
                 (unsigned long)pressTick, (unsigned long)pressCount,
                 (unsigned long)ledPeriodMs);
    }
  }
}

/* Lowest-priority task: prints the system status every 5 seconds. */
static void MonitorTask(void *argument)
{
  (void)argument;
  TickType_t lastWake = xTaskGetTickCount();

  for (;;)
  {
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(MONITOR_PERIOD_MS));   /* exact 5 s period */

    log_printf("[%7lu ms] up | LED %lu ms | presses %lu | free heap %u B | stack free (words) LED %lu, Btn %lu, Mon %lu\r\n",
               (unsigned long)xTaskGetTickCount(),
               (unsigned long)ledPeriodMs,
               (unsigned long)pressCount,
               (unsigned int)xPortGetFreeHeapSize(),
               (unsigned long)uxTaskGetStackHighWaterMark(hLedTask),
               (unsigned long)uxTaskGetStackHighWaterMark(hButtonTask),
               (unsigned long)uxTaskGetStackHighWaterMark(NULL));
  }
}

/* printf protected by a mutex: only one task can use the UART at a time. */
static void log_printf(const char *fmt, ...)
{
  va_list args;
  if (xSemaphoreTake(xUartMutex, pdMS_TO_TICKS(100)) == pdTRUE)
  {
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
    fflush(stdout);
    xSemaphoreGive(xUartMutex);
  }
}

/* ------------------------------------------------------------------------- */
/* Interrupt -> task                                                         */
/* ------------------------------------------------------------------------- */

/* Called from EXTI4_15_IRQHandler (stm32g0xx_it.c) when B1 is pressed.
   An ISR must be short and must only use the ...FromISR() API. */
void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == BUTTON_Pin)
  {
    BaseType_t higherPriorityTaskWoken = pdFALSE;
    TickType_t now = xTaskGetTickCountFromISR();

    xQueueSendFromISR(xButtonQueue, &now, &higherPriorityTaskWoken);

    /* If ButtonTask (prio 3) was waiting, switch to it right after the ISR */
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
  }
}

/* printf() -> _write() (syscalls.c) -> __io_putchar() -> USART2 */
int __io_putchar(int ch)
{
  uint8_t c = (uint8_t)ch;
  HAL_UART_Transmit(&huart2, &c, 1, HAL_MAX_DELAY);
  return ch;
}

/* ------------------------------------------------------------------------- */
/* FreeRTOS hooks                                                            */
/* ------------------------------------------------------------------------- */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
  (void)xTask; (void)pcTaskName;
  Error_Handler();          /* a task used more stack than it was given */
}

void vApplicationMallocFailedHook(void)
{
  Error_Handler();          /* configTOTAL_HEAP_SIZE is too small */
}

/* ------------------------------------------------------------------------- */
/* Hardware initialisation                                                   */
/* ------------------------------------------------------------------------- */

/* HSI16 -> PLL (M=1, N=8, R=2) -> SYSCLK 64 MHz */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState            = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv              = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM            = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN            = 8;
  RCC_OscInitStruct.PLL.PLLP            = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ            = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR            = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider  = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* LD4: push-pull output */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin   = LED_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /* B1: interrupt on falling edge (press) */
  GPIO_InitStruct.Pin  = BUTTON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;           /* external pull-up on the board */
  HAL_GPIO_Init(BUTTON_GPIO_Port, &GPIO_InitStruct);

  /* Lowest priority (3): an ISR that calls FreeRTOS ...FromISR() functions */
  HAL_NVIC_SetPriority(BUTTON_EXTI_IRQn, 3, 0);
  HAL_NVIC_EnableIRQ(BUTTON_EXTI_IRQn);
}

static void MX_USART2_UART_Init(void)
{
  huart2.Instance            = USART2;
  huart2.Init.BaudRate       = 115200;
  huart2.Init.WordLength     = UART_WORDLENGTH_8B;
  huart2.Init.StopBits       = UART_STOPBITS_1;
  huart2.Init.Parity         = UART_PARITY_NONE;
  huart2.Init.Mode           = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl      = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling   = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* Fast blinking LD4 = something went wrong (assert, stack overflow, no heap) */
void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    for (volatile uint32_t i = 0; i < 200000; i++) { }
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file; (void)line;
  Error_Handler();
}
#endif
