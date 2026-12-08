FreeRTOS_LED_ADC  —  NUCLEO-G0B1RE용 FreeRTOS 3-태스크 예제 (LED 2개 + CDS 센서)
=====================================================================

1. 개요
-------
FreeRTOS_LED_Button 예제의 구조(FreeRTOS 커널, SysTick 공유, printf → USART2)를
그대로 두고, 서로 독립적인 태스크 3개를 동시에 실행합니다.

  태스크      우선순위   하는 일
  ---------  --------  -------------------------------------------------------
  Led1Task      2      PA5 (보드 LED LD4)를 1초마다 토글   → 1초 켜짐 / 1초 꺼짐
  Led2Task      2      PA6 (외부 LED)를 0.5초마다 토글     → 0.5초 켜짐 / 0.5초 꺼짐
  AdcTask       1      1초마다 ADC1 채널 1(PA1)의 CDS 센서 값을 읽어
                       원시값(0~4095), 전압(mV), 밝기(%), 막대그래프를 UART로 출력
  (Idle)        0      할 일이 없을 때 커널이 실행

  ADC 설정은 ADC_MultiChannelSingleConversion 예제와 같습니다
  (12비트, 소프트웨어 시작, 폴링, 샘플링 12.5 사이클, ADC 클록 64 MHz / 64).
  다만 채널은 ADC_CHANNEL_1 하나만 사용합니다 (스캔 모드 끔, NbrOfConversion = 1).

2. 하드웨어 연결
----------------
  - LED1 : PA5 = 보드의 LD4 (녹색)        → 배선 필요 없음 (Arduino D13)
  - LED2 : PA6 (Arduino D12)              → PA6 ── 330 Ω ── LED(+) LED(-) ── GND
  - CDS  : PA1 = ADC1_IN1 (Arduino A1)    → 3.3V ── CDS ──┬── PA1
                                                         └── 10 kΩ ── GND
           밝을수록 CDS 저항이 작아져 PA1 전압(=ADC 값)이 커집니다.
  - USART2 (가상 COM) : PA2 TX / PA3 RX, 115200 8N1 → ST-LINK USB로 PC에 연결됨

  참고: STM32G0B1 에서 ADC_CHANNEL_1 은 PA1 입니다.
        (ADC_MultiChannelSingleConversion 의 MspInit 은 PA4 를 아날로그로 설정하고 있지만,
         이 예제는 실제 채널 1 핀인 PA1 을 아날로그 모드로 설정합니다.)
        PA2(ADC_IN2)는 USART2 TX 로 쓰이므로 이 예제에서는 ADC 채널 2 를 쓰지 않습니다.

3. 실행 방법
------------
  1) STM32CubeIDE: File > Import > General > Existing Projects into Workspace
     루트 폴더 = ...\Projects\NUCLEO-G0B1RE\Examples\FreeRTOS_LED_ADC
     ("Copy projects into workspace"는 체크하지 않음)
  2) 빌드(Ctrl+B) 후 FreeRTOS_LED_ADC.launch 로 디버그/실행
  3) 터미널 프로그램에서 STLink Virtual COM Port 를 115200 bps 로 엽니다.
  4) LD4 는 1초, 외부 LED 는 0.5초 간격으로 깜빡이고, 1초마다 CDS 값이 출력됩니다.
     CDS 를 손으로 가리거나 휴대폰 불빛을 비추며 값이 변하는지 확인하세요.

  출력 예)
    === FreeRTOS V10.6.2 : 2 LEDs + CDS sensor ===
    Task1: PA5 1000 ms | Task2: PA6 500 ms | Task3: ADC1_IN1 (PA1) every 1000 ms

    [      0 ms] CDS raw=2731  2200 mV  light  66%  |#############.......|
    [   1000 ms] CDS raw=2718  2190 mV  light  66%  |#############.......|
    [   2000 ms] CDS raw= 812   654 mV  light  19%  |###.................|   ← 손으로 가림

4. 구조상 핵심 포인트
---------------------
  - 태스크 3개가 서로 다른 주기로 동작하지만 코드에는 서로를 기다리는 부분이 없습니다.
    각 태스크는 vTaskDelay / vTaskDelayUntil 로 Blocked 상태가 되고,
    스케줄러가 깨어난 태스크를 실행합니다. (super-loop 로는 타이밍 계산이 복잡해짐)
  - LED 태스크(우선순위 2)를 ADC 태스크(1)보다 높게 두어, printf 가 오래 걸려도
    LED 깜빡임 타이밍이 흔들리지 않습니다.
  - AdcTask 는 vTaskDelayUntil 을 써서 printf 시간과 상관없이 정확히 1초 주기를 지킵니다.
  - ADC 변환은 폴링(HAL_ADC_PollForConversion)이지만 수십 µs 정도로 매우 짧아서
    다른 태스크에 영향이 거의 없습니다.
  - UART 와 ADC 를 쓰는 태스크가 AdcTask 하나뿐이라 뮤텍스가 필요 없습니다.
    다른 태스크도 printf 를 쓰게 되면 FreeRTOS_LED_Button 의 log_printf() 처럼
    뮤텍스로 보호해야 합니다 (FreeRTOS_Mutex 예제 참고).
  - 보정(HAL_ADCEx_Calibration_Start)은 ADC 를 켜기 전에 한 번만 합니다.
  - SysTick(1 ms)을 HAL과 FreeRTOS가 함께 사용합니다 (stm32g0xx_it.c 참고).

5. 폴더 구조
------------
  Inc/   main.h (핀 정의), FreeRTOSConfig.h, stm32g0xx_hal_conf.h
  Src/   main.c (태스크 3개, ADC·GPIO·UART 초기화), stm32g0xx_it.c,
         stm32g0xx_hal_msp.c (USART2·ADC1 클록과 핀), syscalls.c, sysmem.c, system_stm32g0xx.c
  Startup/startup_stm32g0b1retx.s
  Middlewares/FreeRTOS/  커널 소스, portable/GCC/ARM_CM0/, portable/MemMang/heap_4.c
  Drivers/ (링크 폴더) → 저장소의 공통 HAL 드라이버

6. 실습 과제
------------
  - Led1Task 와 Led2Task 를 하나의 함수로 합치고, xTaskCreate 의 인자로
    핀과 주기를 넘겨 보세요 (FreeRTOS_Semaphore 의 WorkerTask 참고).
  - 밝기가 30 % 이하이면 LED2 가 빠르게(100 ms) 깜빡이도록 바꿔 보세요.
    (AdcTask → Led2Task 로 값을 전달: 전역 변수 / 큐 중 어떤 방법이 좋을까요?)
  - ADC 값을 8번 읽어 평균을 내서 출력값의 흔들림을 줄여 보세요.
  - AdcTask 의 우선순위를 3 으로 올려도 LED 타이밍이 괜찮은지 관찰하고 이유를 설명하세요.
