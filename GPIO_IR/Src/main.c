/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    GPIO/GPIO_IOToggle/Src/main.c
  * @author  MCD Application Team
  * @brief   This example describes how to configure and use GPIOs through
  *          the STM32G0xx HAL API.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2020 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */
/* Includes ------------------------------------------------------------------*/
#include "main.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define IR_PORT GPIOB
#define IR_PIN  GPIO_PIN_14
 //SAMSUNG protocol, must be change when using other remote
#define IR_START_LOW_US     4500
#define IR_START_HIGH_US    4500

#define IR_BIT_0_US          560
#define IR_BIT_1_US         1680

#define IR_THRESHOLD_US     1000
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
uint8_t irState = 1;
uint8_t irPrevious = 1;

volatile uint32_t irCount = 0;

// IR decoding variables
uint64_t irData = 0;
uint32_t irBitCount = 0;
uint32_t irStartLow = 0;
uint32_t irStartHigh = 0;
uint32_t irFrameCount = 0;

int irStatus = -1;
/* USER CODE BEGIN PV */
static GPIO_InitTypeDef  GPIO_InitStruct;

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */
/* USER CODE END PFP */



void EXTI4_15_IRQHandler(void){
	HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_3);
}


/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */

static GPIO_PinState IR_ReadPin(void)
{
    irState = HAL_GPIO_ReadPin(IR_PORT, IR_PIN);

    // Detect falling edge
    if (irPrevious == 1 && irState == 0)
    {
        irCount++;
    }

    irPrevious = irState;

    return (GPIO_PinState)irState;
}

static int IR_MeasurePulse(GPIO_PinState level,
                           uint32_t timeoutUs,
                           uint32_t *widthUs)
{
    uint32_t cyclesPerUs = SystemCoreClock / 1000000U;
    uint32_t reload = SysTick->LOAD + 1U;
    uint32_t previous = SysTick->VAL;
    uint32_t elapsed = 0;

    while (1)
    {
        uint32_t now = SysTick->VAL;

        if (previous >= now)
            elapsed += previous - now;
        else
            elapsed += previous + reload - now;

        previous = now;

        if (IR_ReadPin() != level)
        {
            *widthUs = elapsed / cyclesPerUs;
            return 0;
        }

        if (elapsed >= timeoutUs * cyclesPerUs)
        {
            *widthUs = elapsed / cyclesPerUs;
            return -1;
        }
    }
}

static int IR_Read(uint64_t *data)
{
    uint32_t width;
    uint64_t value = 0;
    uint32_t bit;

    // Wait for idle HIGH period
    while (1)
    {
        if (IR_ReadPin() == GPIO_PIN_SET &&
            IR_MeasurePulse(GPIO_PIN_SET, 10000,
                            &width) != 0)
            break;
    }

    // Wait for start signal
    while (IR_ReadPin() == GPIO_PIN_SET)
    {
    }

    irBitCount = 0;

    // Measure start LOW pulse
    if (IR_MeasurePulse(GPIO_PIN_RESET, 12000,
                        &irStartLow) != 0)
        return -2;

    // Samsung or NEC start pulse
    if (!((irStartLow >= 3500 && irStartLow <= 5500) ||
          (irStartLow >= 8000 && irStartLow <= 10000)))
        return -2;

    // Measure start HIGH pulse
    if (IR_MeasurePulse(GPIO_PIN_SET, 6000,
                        &irStartHigh) != 0)
        return -2;

    if (irStartHigh < 3500 || irStartHigh > 5500)
        return -2;

    // Receive data bits
    while (1)
    {
        if (IR_MeasurePulse(GPIO_PIN_RESET, 1000,
                            &width) != 0)
            return -2;

        if (width < 350 || width > 850)
            return -2;

        if (IR_MeasurePulse(GPIO_PIN_SET, 3000,
                            &width) != 0)
        {
        	if (irBitCount == 32 || irBitCount == 48)
            {
                *data = value;
                return 0;
            }

            return -3;
        }

        // Decode bit 0 or bit 1
        if (width >= 350 && width <= 850)
            bit = 0;
        else if (width >= 1200 && width <= 2200)
            bit = 1;
        else
            return -2;

        // Store data (LSB first)
        if (irBitCount < 64)
            value |= ((uint64_t)bit << irBitCount);

        irBitCount++;

        if (irBitCount > 64)
            return -3;
    }
}

int main(void)
{
  /* USER CODE BEGIN 1 */
  /* STM32G0xx HAL library initialization:
       - Configure the Flash prefetch
       - Systick timer is configured by default as source of time base, but user 
         can eventually implement his proper time base source (a general purpose 
         timer for example or other time source), keeping in mind that Time base 
         duration should be kept 1ms since PPP_TIMEOUT_VALUEs are defined and 
         handled in milliseconds basis.
       - Low Level Initialization
     */
  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  /* USER CODE BEGIN 2 */

   /* -1- Enable GPIO Clock (to be able to program the configuration registers) */
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /* -2- Configure EXTI_Line4_15 (connected to PC.13 pin) in interrupt mode */



  /* -2- Configure IO in output push-pull mode to drive external LEDs */

  // Configure IR receiver as digital input
  GPIO_InitStruct.Pin = IR_PIN;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;

  HAL_GPIO_Init(IR_PORT, &GPIO_InitStruct);


  while (1)
  {
      irStatus = IR_Read(&irData);

      if (irStatus == 0)
      {
          irFrameCount++;
      }
  }
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  HAL_PWREx_ControlVoltageScaling(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSI;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
  RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSI;
  RCC_OscInitStruct.PLL.PLLM = RCC_PLLM_DIV1;
  RCC_OscInitStruct.PLL.PLLN = 8;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = RCC_PLLQ_DIV2;
  RCC_OscInitStruct.PLL.PLLR = RCC_PLLR_DIV2;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }


  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}
void Error_Handler(void)
{
    __disable_irq();

    while (1)
    {
    }
}




/* USER CODE BEGIN 4 */
/**
  * @brief  Configures EXTI line 4_15 (connected to PC.13 pin) in interrupt mode
  * @param  None
  * @retval None
  */


/**
  * @brief EXTI line detection callbacks
  * @param GPIO_Pin: Specifies the pins connected EXTI line
  * @retval None
  */


/* USER CODE BEGIN 4 */
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
    ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* Infinite loop */
  while (1)
  {
  }

  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
