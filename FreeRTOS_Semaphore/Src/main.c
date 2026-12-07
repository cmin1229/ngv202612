/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS semaphore example for NUCLEO-G0B1RE
  *
  *  Part A - BINARY semaphore: interrupt -> task synchronisation
  *
  *   +-----------+  xSemaphoreGiveFromISR  +-------------+
  *   | USER btn  | ----------------------> | ButtonTask  |  (priority 3)
  *   | EXTI ISR  |      (xButtonSem)       | Take() ->   |  -> changes LED period
  *   +-----------+                         | wakes up    |  -> prints a message
  *                                         +-------------+
  *   LedTask (priority 2) toggles LD4 with vTaskDelay(period).
  *
  *  Part B - COUNTING semaphore: a resource with 2 slots, 3 users
  *
  *   +----------+   +----------+   +----------+
  *   | Worker1  |   | Worker2  |   | Worker3  |   (priority 1, same code)
  *   +----+-----+   +----+-----+   +----+-----+
  *        \  Take()      |      Take() /
  *         v             v            v
  *        [ xSlotSem : count 2 -> at most 2 workers inside ]
  *
  *  The UART (printf) is protected by a MUTEX so that lines never get mixed.
  *  Output: USART2, 115200 8N1, ST-LINK virtual COM port.
  ******************************************************************************
  */
#include "main.h"
#include <stdio.h>
#include <stdarg.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* ------------------------------------------------------------------------- */
/* Settings                                                                  */
/* ------------------------------------------------------------------------- */
#define BUTTON_TASK_PRIO     ( tskIDLE_PRIORITY + 3 )
#define LED_TASK_PRIO        ( tskIDLE_PRIORITY + 2 )
#define WORKER_TASK_PRIO     ( tskIDLE_PRIORITY + 1 )

#define LED_TASK_STACK       ( 128 )   /* words */
#define BUTTON_TASK_STACK    ( 256 )   /* words: printf needs more stack */
#define WORKER_TASK_STACK    ( 256 )

#define NUM_SLOTS            ( 2 )     /* how many workers may use the resource at once */
#define DEBOUNCE_MS          ( 200 )

static const uint32_t ledPeriods[] = { 500, 100 };   /* ms: slow / fast */

/* Each worker runs the same function with its own parameters */
typedef struct
{
  const char *name;
  uint32_t    workMs;    /* time spent holding a slot   */
  uint32_t    restMs;    /* time spent outside the slot */
} WorkerParam_t;

static const WorkerParam_t workerParams[] =
{
  { "Worker1", 1500, 500 },
  { "Worker2", 1000, 700 },
  { "Worker3", 2000, 300 },
};
#define NUM_WORKERS          ( sizeof(workerParams) / sizeof(workerParams[0]) )

/* ------------------------------------------------------------------------- */
/* Global objects                                                            */
/* ------------------------------------------------------------------------- */
UART_HandleTypeDef huart2;

static SemaphoreHandle_t  xButtonSem;   /* binary  : ISR -> ButtonTask       */
static SemaphoreHandle_t  xSlotSem;     /* counting: NUM_SLOTS free slots    */
static SemaphoreHandle_t  xUartMutex;   /* mutex   : protects printf         */

static volatile uint32_t  ledPeriodMs = 500;
static volatile uint32_t  slotsInUse  = 0;   /* only for display */

/* ------------------------------------------------------------------------- */
/* Function prototypes                                                       */
/* ------------------------------------------------------------------------- */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void LedTask(void *argument);
static void ButtonTask(void *argument);
static void WorkerTask(void *argument);
static void log_printf(const char *fmt, ...);

/* ------------------------------------------------------------------------- */
int main(void)
{
  HAL_Init();                 /* SysTick 1 ms (shared with FreeRTOS, see stm32g0xx_it.c) */
  SystemClock_Config();       /* 64 MHz */
  MX_GPIO_Init();             /* LD4 output, USER button EXTI */
  MX_USART2_UART_Init();      /* 115200 8N1 */

  printf("\r\n=== FreeRTOS %s semaphore demo ===\r\n", tskKERNEL_VERSION_NUMBER);

  /* 1) Semaphores (binary starts EMPTY = 0, counting starts FULL = NUM_SLOTS) */
  xButtonSem = xSemaphoreCreateBinary();
  xSlotSem   = xSemaphoreCreateCounting(NUM_SLOTS, NUM_SLOTS);
  xUartMutex = xSemaphoreCreateMutex();
  configASSERT(xButtonSem != NULL);
  configASSERT(xSlotSem != NULL);
  configASSERT(xUartMutex != NULL);
  vQueueAddToRegistry(xButtonSem, "BtnSem");
  vQueueAddToRegistry(xSlotSem, "SlotSem");
  vQueueAddToRegistry(xUartMutex, "UartMtx");

  /* 2) Tasks: three workers share ONE function, each gets its own parameters */
  configASSERT(xTaskCreate(ButtonTask, "Button", BUTTON_TASK_STACK, NULL, BUTTON_TASK_PRIO, NULL) == pdPASS);
  configASSERT(xTaskCreate(LedTask,    "LED",    LED_TASK_STACK,    NULL, LED_TASK_PRIO,    NULL) == pdPASS);
  for (uint32_t i = 0; i < NUM_WORKERS; i++)
  {
    configASSERT(xTaskCreate(WorkerTask, workerParams[i].name, WORKER_TASK_STACK,
                             (void *)&workerParams[i], WORKER_TASK_PRIO, NULL) == pdPASS);
  }

  /* 3) Start the scheduler: this call never returns */
  vTaskStartScheduler();

  /* Only reached if there was not enough heap for the idle task */
  Error_Handler();
}

/* ------------------------------------------------------------------------- */
/* Part A: binary semaphore (interrupt -> task)                              */
/* ------------------------------------------------------------------------- */

/* Toggles LD4. The period is changed by ButtonTask. */
static void LedTask(void *argument)
{
  (void)argument;
  for (;;)
  {
    HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
    vTaskDelay(pdMS_TO_TICKS(ledPeriodMs));
  }
}

/* Sleeps on the binary semaphore until the button ISR "gives" it. */
static void ButtonTask(void *argument)
{
  (void)argument;
  TickType_t lastTick = 0;
  uint32_t   presses = 0;
  uint32_t   index = 0;

  for (;;)
  {
    /* Blocked (0 % CPU) until the ISR gives the semaphore */
    if (xSemaphoreTake(xButtonSem, portMAX_DELAY) == pdTRUE)
    {
      TickType_t now = xTaskGetTickCount();
      if ((now - lastTick) < pdMS_TO_TICKS(DEBOUNCE_MS))
      {
        continue;                       /* contact bounce: ignore */
      }
      lastTick = now;

      index = (index + 1U) % (sizeof(ledPeriods) / sizeof(ledPeriods[0]));
      ledPeriodMs = ledPeriods[index];
      presses++;

      log_printf("[%7lu ms] ** Button #%lu -> LED %lu ms | free slots %lu/%u\r\n",
                 (unsigned long)now, (unsigned long)presses, (unsigned long)ledPeriodMs,
                 (unsigned long)uxSemaphoreGetCount(xSlotSem), NUM_SLOTS);
    }
  }
}

/* Called from EXTI4_15_IRQHandler (stm32g0xx_it.c) when B1 is pressed.
   Giving a semaphore is the lightest way to say "something happened". */
void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == BUTTON_Pin)
  {
    BaseType_t higherPriorityTaskWoken = pdFALSE;

    xSemaphoreGiveFromISR(xButtonSem, &higherPriorityTaskWoken);

    /* If ButtonTask (prio 3) was waiting, switch to it right after the ISR */
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
  }
}

/* ------------------------------------------------------------------------- */
/* Part B: counting semaphore (2 slots shared by 3 workers)                  */
/* ------------------------------------------------------------------------- */
static void WorkerTask(void *argument)
{
  const WorkerParam_t *p = (const WorkerParam_t *)argument;
  uint32_t inUse;

  for (;;)
  {
    log_printf("[%7lu ms] %s waits     (free %lu)\r\n",
               (unsigned long)xTaskGetTickCount(), p->name,
               (unsigned long)uxSemaphoreGetCount(xSlotSem));

    /* Take one slot: count-1. If the count is 0 the task blocks here. */
    xSemaphoreTake(xSlotSem, portMAX_DELAY);

    taskENTER_CRITICAL();
    inUse = ++slotsInUse;
    taskEXIT_CRITICAL();
    log_printf("[%7lu ms] %s IN  -> in use %lu/%u\r\n",
               (unsigned long)xTaskGetTickCount(), p->name, (unsigned long)inUse, NUM_SLOTS);

    vTaskDelay(pdMS_TO_TICKS(p->workMs));      /* "use" the shared resource */

    taskENTER_CRITICAL();
    inUse = --slotsInUse;
    taskEXIT_CRITICAL();
    log_printf("[%7lu ms] %s OUT -> in use %lu/%u\r\n",
               (unsigned long)xTaskGetTickCount(), p->name, (unsigned long)inUse, NUM_SLOTS);

    /* Give the slot back: count+1, wakes one waiting worker */
    xSemaphoreGive(xSlotSem);

    vTaskDelay(pdMS_TO_TICKS(p->restMs));
  }
}

/* ------------------------------------------------------------------------- */
/* printf protected by a mutex: only one task can use the UART at a time.    */
/* ------------------------------------------------------------------------- */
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
