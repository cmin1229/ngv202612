/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS mutex example for NUCLEO-G0B1RE
  *
  *  Two tasks with the SAME priority share ONE UART:
  *
  *     Task1  prints "11111111111111111111"  (20 x '1')  then a new line
  *     Task0  prints "00000000000000000000"  (20 x '0')  then a new line
  *
  *  Each character is followed by vTaskDelay(10 ms), so a line takes ~200 ms
  *  and the scheduler switches between the two tasks in the middle of a line.
  *
  *   Mutex OFF :  10101010101010101010101010101010101010
  *                (the two lines are mixed: a "race condition")
  *
  *   Mutex ON  :  11111111111111111111
  *                00000000000000000000
  *                (a task keeps the mutex for the whole line)
  *
  *  Press the USER button (B1) to switch between OFF and ON while running.
  *  LD4 on = mutex ON, LD4 off = mutex OFF.
  *  Output: USART2, 115200 8N1, ST-LINK virtual COM port.
  ******************************************************************************
  */
#include "main.h"
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

/* ------------------------------------------------------------------------- */
/* Settings                                                                  */
/* ------------------------------------------------------------------------- */
#define USE_MUTEX_AT_START   ( 0 )     /* 0: start WITHOUT mutex, 1: start WITH mutex */

#define CHARS_PER_LINE       ( 20 )    /* each task prints its character 20 times      */
#define CHAR_DELAY_MS        ( 5 )    /* pause after every character (gives the CPU away) */
#define LINE_GAP_MS          ( 30 )   /* pause between two lines of the same task      */
#define DEBOUNCE_MS          ( 200 )

#define PRINT_TASK_PRIO      ( tskIDLE_PRIORITY + 2 )   /* Task1 and Task0: SAME priority */
#define BUTTON_TASK_PRIO     ( tskIDLE_PRIORITY + 3 )
#define PRINT_TASK_STACK     ( 128 )   /* words */
#define BUTTON_TASK_STACK    ( 128 )

/* ------------------------------------------------------------------------- */
/* Global objects                                                            */
/* ------------------------------------------------------------------------- */
UART_HandleTypeDef huart2;

static SemaphoreHandle_t  xUartMutex;   /* protects the UART: one line at a time */
static SemaphoreHandle_t  xButtonSem;   /* button ISR -> ButtonTask              */

static volatile uint8_t   useMutex = USE_MUTEX_AT_START;

static const char         ONE  = '1';   /* parameter for Task1 */
static const char         ZERO = '0';   /* parameter for Task0 */

/* ------------------------------------------------------------------------- */
/* Function prototypes                                                       */
/* ------------------------------------------------------------------------- */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void PrintTask(void *argument);
static void ButtonTask(void *argument);
static void uart_putc(char c);
static void uart_puts(const char *s);
static void print_line(char ch);
static void print_line_with_mutex(char ch);

/* ------------------------------------------------------------------------- */
int main(void)
{
  HAL_Init();                 /* SysTick 1 ms (shared with FreeRTOS, see stm32g0xx_it.c) */
  SystemClock_Config();       /* 64 MHz */
  MX_GPIO_Init();             /* LD4 output, USER button EXTI */
  MX_USART2_UART_Init();      /* 115200 8N1 */

  printf("\r\n=== FreeRTOS %s mutex demo ===\r\n", tskKERNEL_VERSION_NUMBER);
  printf("Press B1 to switch the mutex ON / OFF. Now: mutex %s\r\n\r\n", useMutex ? "ON" : "OFF");
  HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, useMutex ? GPIO_PIN_SET : GPIO_PIN_RESET);

  /* 1) Kernel objects */
  xUartMutex = xSemaphoreCreateMutex();
  xButtonSem = xSemaphoreCreateBinary();
  configASSERT(xUartMutex != NULL);
  configASSERT(xButtonSem != NULL);
  vQueueAddToRegistry(xUartMutex, "UartMtx");
  vQueueAddToRegistry(xButtonSem, "BtnSem");

  /* 2) Two tasks run the SAME function; the parameter decides '1' or '0' */
  configASSERT(xTaskCreate(PrintTask,  "Task1",  PRINT_TASK_STACK,  (void *)&ONE,  PRINT_TASK_PRIO,  NULL) == pdPASS);
  configASSERT(xTaskCreate(PrintTask,  "Task0",  PRINT_TASK_STACK,  (void *)&ZERO, PRINT_TASK_PRIO,  NULL) == pdPASS);
  configASSERT(xTaskCreate(ButtonTask, "Button", BUTTON_TASK_STACK, NULL,          BUTTON_TASK_PRIO, NULL) == pdPASS);

  /* 3) Start the scheduler: this call never returns */
  vTaskStartScheduler();

  /* Only reached if there was not enough heap for the idle task */
  Error_Handler();
}

/* ------------------------------------------------------------------------- */
/* The two printing tasks                                                    */
/* ------------------------------------------------------------------------- */
static void PrintTask(void *argument)
{
  const char ch = *(const char *)argument;     /* '1' for Task1, '0' for Task0 */

  for (;;)
  {
    if (useMutex)
    {
      print_line_with_mutex(ch);   /* the whole line is printed as one block */
    }
    else
    {
      print_line(ch);              /* the other task can cut in at any time */
    }
    vTaskDelay(pdMS_TO_TICKS(LINE_GAP_MS));
  }
}

/* One line WITHOUT protection: 20 characters + CR LF.
   vTaskDelay() after each character lets the other task run in between. */
static void print_line(char ch)
{
  for (uint32_t i = 0; i < CHARS_PER_LINE; i++)
  {
    uart_putc(ch);
    vTaskDelay(pdMS_TO_TICKS(CHAR_DELAY_MS));
  }
  uart_puts("\r\n");
}

/* The same line, but only while holding the UART mutex
   (same pattern as log_printf() in FreeRTOS_LED_Button). */
static void print_line_with_mutex(char ch)
{
  /* portMAX_DELAY: a line takes ~200 ms, so wait as long as needed
     (a 100 ms timeout like log_printf() would skip lines here). */
  if (xSemaphoreTake(xUartMutex, portMAX_DELAY) == pdTRUE)
  {
    print_line(ch);                 /* even while this task sleeps in vTaskDelay(),
                                       the other task cannot take the mutex      */
    xSemaphoreGive(xUartMutex);     /* always give back what you took */
  }
}

/* ------------------------------------------------------------------------- */
/* Button: switch mutex ON / OFF                                             */
/* ------------------------------------------------------------------------- */
static void ButtonTask(void *argument)
{
  (void)argument;
  TickType_t lastTick = 0;

  for (;;)
  {
    xSemaphoreTake(xButtonSem, portMAX_DELAY);          /* wait for B1 */

    TickType_t now = xTaskGetTickCount();
    if ((now - lastTick) < pdMS_TO_TICKS(DEBOUNCE_MS))
    {
      continue;                                         /* contact bounce */
    }
    lastTick = now;

    useMutex = !useMutex;
    HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, useMutex ? GPIO_PIN_SET : GPIO_PIN_RESET);

    /* The banner itself is printed under the mutex */
    xSemaphoreTake(xUartMutex, portMAX_DELAY);
    uart_puts(useMutex ? "\r\n----- [B1] mutex ON  -----\r\n"
                       : "\r\n----- [B1] mutex OFF -----\r\n");
    xSemaphoreGive(xUartMutex);
  }
}

/* Called from EXTI4_15_IRQHandler (stm32g0xx_it.c) when B1 is pressed */
void HAL_GPIO_EXTI_Falling_Callback(uint16_t GPIO_Pin)
{
  if (GPIO_Pin == BUTTON_Pin)
  {
    BaseType_t higherPriorityTaskWoken = pdFALSE;
    xSemaphoreGiveFromISR(xButtonSem, &higherPriorityTaskWoken);
    portYIELD_FROM_ISR(higherPriorityTaskWoken);
  }
}

/* ------------------------------------------------------------------------- */
/* UART output, register level                                               */
/* ------------------------------------------------------------------------- */

/* Send ONE character. Interrupts are blocked (PRIMASK) only for this one
   character, so a single character is never broken - but a whole LINE is
   not protected. Protecting the line is the job of the mutex. */
static void uart_putc(char c)
{
  uint32_t primask = __get_PRIMASK();
  __disable_irq();
  while ((USART2->ISR & USART_ISR_TXE_TXFNF) == 0U)
  {
    /* wait until the transmit data register is empty */
  }
  USART2->TDR = (uint8_t)c;
  __set_PRIMASK(primask);
}

static void uart_puts(const char *s)
{
  while (*s != '\0')
  {
    uart_putc(*s++);
  }
}

/* printf() -> _write() (syscalls.c) -> __io_putchar() -> USART2 */
int __io_putchar(int ch)
{
  uart_putc((char)ch);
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
