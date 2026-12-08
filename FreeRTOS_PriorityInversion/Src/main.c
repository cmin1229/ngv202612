/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS priority inversion / priority inheritance demo
  *          for NUCLEO-G0B1RE
  *
  *  Three tasks, one shared resource (protected by a "lock"):
  *
  *    H  HighTask    priority 3   needs the lock, deadline 500 ms
  *    M  MediumTask  priority 2   long CPU job (1000 ms), never uses the lock
  *    L  LowTask     priority 1   holds the lock for a 300 ms job
  *
  *  Every 3 s LowTask starts one "cycle":
  *    1) L takes the lock
  *    2) H wakes up and asks for the lock -> H is Blocked (L has it)
  *    3) M wakes up (it does not need the lock)
  *
  *  Lock = BINARY SEMAPHORE (no inheritance, default):
  *    M (2) > L (1)  -> M runs its whole 1000 ms job first, L cannot finish,
  *    H waits for M although H has the higher priority  => PRIORITY INVERSION
  *    H waits about 1300 ms -> deadline missed.
  *
  *  Lock = MUTEX (priority inheritance, after pressing the PB3 switch):
  *    while H waits for L's mutex, L runs with H's priority (3) -> M cannot
  *    preempt L, L finishes in 300 ms, gives the mutex, H runs  => OK
  *
  *  Switch on PB3 (or B1): toggles inheritance OFF / ON.  LD4 on = ON.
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
#define HIGH_PRIO            ( tskIDLE_PRIORITY + 3 )
#define MEDIUM_PRIO          ( tskIDLE_PRIORITY + 2 )
#define LOW_PRIO             ( tskIDLE_PRIORITY + 1 )
#define TASK_STACK           ( 256 )   /* words (printf-style output) */

#define CYCLE_PERIOD_MS      ( 3000 )  /* one demonstration cycle every 3 s */
#define LOW_JOB_MS           ( 300 )   /* L holds the lock for 300 ms of CPU work */
#define MEDIUM_JOB_MS        ( 1000 )  /* M needs 1000 ms of CPU work          */
#define MEDIUM_STEP_MS       ( 250 )   /* M prints its progress every 250 ms   */
#define HIGH_DEADLINE_MS     ( 500 )   /* H must get the lock within 500 ms    */
#define DEBOUNCE_MS          ( 250 )

/* ------------------------------------------------------------------------- */
/* Global objects                                                            */
/* ------------------------------------------------------------------------- */
UART_HandleTypeDef huart2;

static SemaphoreHandle_t  xBinSem;      /* lock without priority inheritance */
static SemaphoreHandle_t  xMutex;       /* lock with    priority inheritance */
static SemaphoreHandle_t  xLock;        /* the lock used in the current cycle */

static TaskHandle_t       hHigh, hMedium, hLow;

static volatile uint8_t   useInheritance = 0;   /* toggled by the switch */
static volatile uint8_t   modeChanged    = 0;
static uint32_t           loopsPerMs;           /* for burn_cpu() */

/* ------------------------------------------------------------------------- */
/* Function prototypes                                                       */
/* ------------------------------------------------------------------------- */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void HighTask(void *argument);
static void MediumTask(void *argument);
static void LowTask(void *argument);
static void calibrate_cpu(void);
static void burn_cpu(uint32_t ms);
static void log_msg(const char *fmt, ...);

/* ------------------------------------------------------------------------- */
int main(void)
{
  HAL_Init();                 /* SysTick 1 ms (shared with FreeRTOS, see stm32g0xx_it.c) */
  SystemClock_Config();       /* 64 MHz */
  MX_GPIO_Init();             /* LD4, PB3 switch + B1 (EXTI) */
  MX_USART2_UART_Init();      /* 115200 8N1 */
  calibrate_cpu();            /* must run before any FreeRTOS call */

  printf("\r\n=== FreeRTOS %s : priority inversion demo ===\r\n", tskKERNEL_VERSION_NUMBER);
  printf("H(3) needs the lock | M(2) 1000 ms job | L(1) holds the lock 300 ms\r\n");
  printf("Press the PB3 switch (or B1) to toggle priority inheritance.\r\n");

  /* 1) Two kinds of lock for the same resource */
  xBinSem = xSemaphoreCreateBinary();     /* created EMPTY ...           */
  xSemaphoreGive(xBinSem);                /* ... so give it once = free  */
  xMutex  = xSemaphoreCreateMutex();      /* created free, has inheritance */
  configASSERT(xBinSem != NULL);
  configASSERT(xMutex != NULL);
  xLock = xBinSem;
  vQueueAddToRegistry(xBinSem, "BinSem");
  vQueueAddToRegistry(xMutex, "Mutex");

  /* 2) Three tasks with three different priorities */
  configASSERT(xTaskCreate(HighTask,   "H", TASK_STACK, NULL, HIGH_PRIO,   &hHigh)   == pdPASS);
  configASSERT(xTaskCreate(MediumTask, "M", TASK_STACK, NULL, MEDIUM_PRIO, &hMedium) == pdPASS);
  configASSERT(xTaskCreate(LowTask,    "L", TASK_STACK, NULL, LOW_PRIO,    &hLow)    == pdPASS);

  /* 3) Start the scheduler: this call never returns */
  vTaskStartScheduler();

  /* Only reached if there was not enough heap for the idle task */
  Error_Handler();
}

/* ------------------------------------------------------------------------- */
/* L : low priority, owns the lock for a short job                           */
/* ------------------------------------------------------------------------- */
static void LowTask(void *argument)
{
  (void)argument;
  uint32_t cycle = 0;

  for (;;)
  {
    vTaskDelay(pdMS_TO_TICKS(CYCLE_PERIOD_MS));

    /* Choose the lock for this cycle (the switch only takes effect here) */
    cycle++;
    xLock = useInheritance ? xMutex : xBinSem;
    if (modeChanged)
    {
      modeChanged = 0;
      log_msg("\r\n*** switch pressed: priority inheritance %s ***\r\n", useInheritance ? "ON" : "OFF");
    }
    log_msg("\r\n===== cycle %lu : lock = %s =====\r\n", (unsigned long)cycle,
            useInheritance ? "MUTEX (priority inheritance ON)" : "BINARY SEMAPHORE (no inheritance)");

    /* 1) L takes the lock */
    xSemaphoreTake(xLock, portMAX_DELAY);
    log_msg("[%6lu] L(%lu): took the lock, starts a %d ms job\r\n",
            (unsigned long)xTaskGetTickCount(), (unsigned long)uxTaskPriorityGet(NULL), LOW_JOB_MS);

    /* 2) H wakes up -> preempts L at once, asks for the lock, gets Blocked */
    xTaskNotifyGive(hHigh);

    /* With the mutex, L has now INHERITED H's priority (3) */
    log_msg("[%6lu] L(%lu): back to work, H is waiting for my lock\r\n",
            (unsigned long)xTaskGetTickCount(), (unsigned long)uxTaskPriorityGet(NULL));

    /* 3) M wakes up. Without inheritance M(2) > L(1) -> M runs NOW.
          With inheritance    L(3) > M(2)          -> L keeps the CPU. */
    xTaskNotifyGive(hMedium);

    burn_cpu(LOW_JOB_MS);                      /* the work done while holding the lock */

    log_msg("[%6lu] L(%lu): job done, gives the lock\r\n",
            (unsigned long)xTaskGetTickCount(), (unsigned long)uxTaskPriorityGet(NULL));
    xSemaphoreGive(xLock);                     /* with the mutex: L drops back to 1 */
  }
}

/* ------------------------------------------------------------------------- */
/* M : medium priority, long job, has nothing to do with the lock            */
/* ------------------------------------------------------------------------- */
static void MediumTask(void *argument)
{
  (void)argument;

  for (;;)
  {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* woken up by LowTask */
    log_msg("[%6lu] M(2): woke up, %d ms job (does not use the lock)\r\n",
            (unsigned long)xTaskGetTickCount(), MEDIUM_JOB_MS);

    for (uint32_t done = MEDIUM_STEP_MS; done <= MEDIUM_JOB_MS; done += MEDIUM_STEP_MS)
    {
      burn_cpu(MEDIUM_STEP_MS);
      log_msg("[%6lu] M(2): working %4lu / %d ms\r\n",
              (unsigned long)xTaskGetTickCount(), (unsigned long)done, MEDIUM_JOB_MS);
    }
    log_msg("[%6lu] M(2): finished\r\n", (unsigned long)xTaskGetTickCount());
  }
}

/* ------------------------------------------------------------------------- */
/* H : high priority, needs the lock within its deadline                     */
/* ------------------------------------------------------------------------- */
static void HighTask(void *argument)
{
  (void)argument;

  for (;;)
  {
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);   /* woken up by LowTask */

    TickType_t start = xTaskGetTickCount();
    log_msg("[%6lu] H(3): needs the lock -> Blocked (L has it)\r\n", (unsigned long)start);

    xSemaphoreTake(xLock, portMAX_DELAY);
    uint32_t waited = (uint32_t)(xTaskGetTickCount() - start);

    if (waited > HIGH_DEADLINE_MS)
    {
      log_msg("[%6lu] H(3): got the lock after %lu ms  -> DEADLINE (%d ms) MISSED! priority inversion\r\n",
              (unsigned long)xTaskGetTickCount(), (unsigned long)waited, HIGH_DEADLINE_MS);
    }
    else
    {
      log_msg("[%6lu] H(3): got the lock after %lu ms  -> OK (deadline %d ms)\r\n",
              (unsigned long)xTaskGetTickCount(), (unsigned long)waited, HIGH_DEADLINE_MS);
    }
    xSemaphoreGive(xLock);
  }
}

/* ------------------------------------------------------------------------- */
/* Switch (PB3) and B1: toggle priority inheritance                          */
/* ------------------------------------------------------------------------- */
void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
  static TickType_t lastTick = 0;

  if ((GPIO_Pin == SW_Pin) || (GPIO_Pin == BUTTON_Pin))
  {
    TickType_t now = xTaskGetTickCountFromISR();
    if ((now - lastTick) >= pdMS_TO_TICKS(DEBOUNCE_MS))   /* ignore contact bounce */
    {
      lastTick = now;
      useInheritance = !useInheritance;        /* used from the next cycle on */
      modeChanged = 1;
      HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, useInheritance ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
  }
}

/* ------------------------------------------------------------------------- */
/* Helpers                                                                   */
/* ------------------------------------------------------------------------- */

/* Measure how many empty loops the CPU runs in 1 ms (before the scheduler) */
static void calibrate_cpu(void)
{
  const uint32_t loops = 1000000U;
  uint32_t t0 = HAL_GetTick();
  for (volatile uint32_t i = 0; i < loops; i++) { }
  uint32_t ms = HAL_GetTick() - t0;
  loopsPerMs = loops / ((ms != 0U) ? ms : 1U);
}

/* Keep the CPU busy for 'ms' milliseconds of REAL work.
   (vTaskDelay would give the CPU away - here the task really needs the CPU) */
static void burn_cpu(uint32_t ms)
{
  const uint32_t loops = ms * loopsPerMs;      /* same loop as calibrate_cpu() */
  for (volatile uint32_t i = 0; i < loops; i++) { }
}

/* One whole line to the UART. vTaskSuspendAll() stops task switching (not
   interrupts) while the line is sent, so lines from different tasks never mix.
   A mutex is NOT used here on purpose: it would have priority inheritance
   itself and change the experiment. */
static void log_msg(const char *fmt, ...)
{
  static char line[128];
  va_list args;

  vTaskSuspendAll();
  va_start(args, fmt);
  int n = vsnprintf(line, sizeof(line), fmt, args);
  va_end(args);
  if (n > 0)
  {
    HAL_UART_Transmit(&huart2, (uint8_t *)line, (uint16_t)((n < (int)sizeof(line)) ? n : (int)sizeof(line) - 1), HAL_MAX_DELAY);
  }
  (void)xTaskResumeAll();
}

/* printf() -> _write() (syscalls.c) -> __io_putchar() -> USART2 (start-up text) */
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
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  /* LD4: push-pull output, OFF = inheritance OFF */
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin   = LED_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(LED_GPIO_Port, &GPIO_InitStruct);

  /* PB3 switch: input with internal pull-up, interrupt on falling edge (press) */
  GPIO_InitStruct.Pin  = SW_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  HAL_GPIO_Init(SW_GPIO_Port, &GPIO_InitStruct);

  /* B1: same function (external pull-up on the board) */
  GPIO_InitStruct.Pin  = BUTTON_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(BUTTON_GPIO_Port, &GPIO_InitStruct);

  /* Lowest priority (3) for interrupts that touch FreeRTOS */
  HAL_NVIC_SetPriority(SW_EXTI_IRQn, 3, 0);
  HAL_NVIC_EnableIRQ(SW_EXTI_IRQn);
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
