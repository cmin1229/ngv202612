/**
  ******************************************************************************
  * @file    main.c
  * @brief   FreeRTOS example for NUCLEO-G0B1RE: 2 LEDs + CDS light sensor
  *
  *   +------------+   +------------+   +----------------------------------+
  *   | Led1Task   |   | Led2Task   |   | AdcTask                          |
  *   | prio 2     |   | prio 2     |   | prio 1                           |
  *   | PA5 (LD4)  |   | PA6 (ext.) |   | every 1 s: ADC1_IN1 (PA1, CDS)   |
  *   | toggle     |   | toggle     |   |  -> raw value, mV, light %       |
  *   | every 1 s  |   | every 0.5 s|   |  -> printf -> USART2 (VCP)       |
  *   +------------+   +------------+   +----------------------------------+
  *
  *  The three tasks are independent: each one waits with vTaskDelay /
  *  vTaskDelayUntil and the scheduler runs whichever task is ready.
  *  Output: USART2, 115200 8N1, ST-LINK virtual COM port.
  ******************************************************************************
  */
#include "main.h"
#include <stdio.h>

#include "FreeRTOS.h"
#include "task.h"

/* ------------------------------------------------------------------------- */
/* Settings                                                                  */
/* ------------------------------------------------------------------------- */
#define LED1_PERIOD_MS       ( 1000 )  /* task 1: PA5 toggles every 1 s   */
#define LED2_PERIOD_MS       ( 500 )   /* task 2: PA6 toggles every 0.5 s */
#define ADC_PERIOD_MS        ( 1000 )  /* task 3: one reading every 1 s   */

#define LED_TASK_PRIO        ( tskIDLE_PRIORITY + 2 )
#define ADC_TASK_PRIO        ( tskIDLE_PRIORITY + 1 )
#define LED_TASK_STACK       ( 128 )   /* words */
#define ADC_TASK_STACK       ( 256 )   /* words: printf needs more stack */

#define VREF_MV              ( 3300U ) /* VDDA on the Nucleo board */
#define ADC_MAX              ( 4095U ) /* 12-bit result: 0 .. 4095 */
#define BAR_WIDTH            ( 20 )

/* ------------------------------------------------------------------------- */
/* Global objects                                                            */
/* ------------------------------------------------------------------------- */
UART_HandleTypeDef huart2;
ADC_HandleTypeDef  hadc1;

/* ------------------------------------------------------------------------- */
/* Function prototypes                                                       */
/* ------------------------------------------------------------------------- */
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_ADC1_Init(void);
static void Led1Task(void *argument);
static void Led2Task(void *argument);
static void AdcTask(void *argument);
static uint32_t read_cds(void);

/* ------------------------------------------------------------------------- */
int main(void)
{
  HAL_Init();                 /* SysTick 1 ms (shared with FreeRTOS, see stm32g0xx_it.c) */
  SystemClock_Config();       /* 64 MHz */
  MX_GPIO_Init();             /* PA5, PA6 outputs */
  MX_USART2_UART_Init();      /* 115200 8N1 */
  MX_ADC1_Init();             /* ADC1, channel 1 (PA1), 12 bit */

  /* Calibrate once, before the ADC is enabled (improves accuracy) */
  if (HAL_ADCEx_Calibration_Start(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  printf("\r\n=== FreeRTOS %s : 2 LEDs + CDS sensor ===\r\n", tskKERNEL_VERSION_NUMBER);
  printf("Task1: PA5 %d ms | Task2: PA6 %d ms | Task3: ADC1_IN1 (PA1) every %d ms\r\n\r\n",
         LED1_PERIOD_MS, LED2_PERIOD_MS, ADC_PERIOD_MS);

  /* Create the three tasks */
  configASSERT(xTaskCreate(Led1Task, "LED1", LED_TASK_STACK, NULL, LED_TASK_PRIO, NULL) == pdPASS);
  configASSERT(xTaskCreate(Led2Task, "LED2", LED_TASK_STACK, NULL, LED_TASK_PRIO, NULL) == pdPASS);
  configASSERT(xTaskCreate(AdcTask,  "ADC",  ADC_TASK_STACK, NULL, ADC_TASK_PRIO, NULL) == pdPASS);

  /* Start the scheduler: this call never returns */
  vTaskStartScheduler();

  /* Only reached if there was not enough heap for the idle task */
  Error_Handler();
}

/* ------------------------------------------------------------------------- */
/* Task 1: LED on PA5 (LD4), toggles every 1 s                               */
/* ------------------------------------------------------------------------- */
static void Led1Task(void *argument)
{
  (void)argument;
  for (;;)
  {
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
    vTaskDelay(pdMS_TO_TICKS(LED1_PERIOD_MS));
  }
}

/* ------------------------------------------------------------------------- */
/* Task 2: LED on PA6 (external), toggles every 0.5 s                        */
/* ------------------------------------------------------------------------- */
static void Led2Task(void *argument)
{
  (void)argument;
  for (;;)
  {
    HAL_GPIO_TogglePin(LED2_GPIO_Port, LED2_Pin);
    vTaskDelay(pdMS_TO_TICKS(LED2_PERIOD_MS));
  }
}

/* ------------------------------------------------------------------------- */
/* Task 3: read the CDS sensor and print the value                           */
/* ------------------------------------------------------------------------- */
static void AdcTask(void *argument)
{
  (void)argument;
  TickType_t lastWake = xTaskGetTickCount();
  char bar[BAR_WIDTH + 1];

  for (;;)
  {
    uint32_t raw     = read_cds();                     /* 0 .. 4095        */
    uint32_t mv      = (raw * VREF_MV) / ADC_MAX;      /* 0 .. 3300 mV     */
    uint32_t percent = (raw * 100U) / ADC_MAX;         /* 0 .. 100 %       */
    uint32_t filled  = (raw * BAR_WIDTH) / ADC_MAX;    /* simple bar graph */

    for (uint32_t i = 0; i < BAR_WIDTH; i++)
    {
      bar[i] = (i < filled) ? '#' : '.';
    }
    bar[BAR_WIDTH] = '\0';

    printf("[%7lu ms] CDS raw=%4lu  %4lu mV  light %3lu%%  |%s|\r\n",
           (unsigned long)xTaskGetTickCount(), (unsigned long)raw,
           (unsigned long)mv, (unsigned long)percent, bar);

    /* Exactly every ADC_PERIOD_MS, no matter how long printf took */
    vTaskDelayUntil(&lastWake, pdMS_TO_TICKS(ADC_PERIOD_MS));
  }
}

/* One single conversion of ADC1_IN1 (polling: a few tens of us at 1 MHz ADC clock).
   Only AdcTask uses the ADC and the UART, so no mutex is needed here. */
static uint32_t read_cds(void)
{
  uint32_t value = 0;

  HAL_ADC_Start(&hadc1);                                 /* ADSTART = 1           */
  if (HAL_ADC_PollForConversion(&hadc1, 10) == HAL_OK)   /* wait for EOC (10 ms)  */
  {
    value = HAL_ADC_GetValue(&hadc1);                    /* read ADC_DR           */
  }
  HAL_ADC_Stop(&hadc1);
  return value;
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

  /* PA5 (LD4) and PA6 (external LED): push-pull outputs, start OFF */
  HAL_GPIO_WritePin(GPIOA, LED1_Pin | LED2_Pin, GPIO_PIN_RESET);
  GPIO_InitStruct.Pin   = LED1_Pin | LED2_Pin;
  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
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

/* ADC1: single conversion of channel 1 (PA1), started by software.
   Same settings as ADC_MultiChannelSingleConversion, but only ONE channel. */
static void MX_ADC1_Init(void)
{
  ADC_ChannelConfTypeDef sConfig = {0};

  hadc1.Instance                   = ADC1;
  hadc1.Init.ClockPrescaler        = ADC_CLOCK_ASYNC_DIV64;     /* 64 MHz / 64 = 1 MHz */
  hadc1.Init.Resolution            = ADC_RESOLUTION_12B;        /* 0 .. 4095           */
  hadc1.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
  hadc1.Init.ScanConvMode          = ADC_SCAN_DISABLE;          /* one channel only    */
  hadc1.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
  hadc1.Init.LowPowerAutoWait      = DISABLE;
  hadc1.Init.LowPowerAutoPowerOff  = DISABLE;
  hadc1.Init.ContinuousConvMode    = DISABLE;                   /* one result per start */
  hadc1.Init.NbrOfConversion       = 1;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
  hadc1.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;
  hadc1.Init.OversamplingMode      = DISABLE;
  hadc1.Init.SamplingTimeCommon1   = ADC_SAMPLETIME_12CYCLES_5;
  hadc1.Init.TriggerFrequencyMode  = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  sConfig.Channel      = CDS_ADC_CHANNEL;                       /* ADC_CHANNEL_1 = PA1 */
  sConfig.Rank         = ADC_REGULAR_RANK_1;
  sConfig.SamplingTime = ADC_SAMPLINGTIME_COMMON_1;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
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
    HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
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
