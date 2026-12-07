FreeRTOS_LED_Button  —  NUCLEO-G0B1RE용 FreeRTOS 기초 예제
=====================================================================

1. 개요
-------
FreeRTOS(커널 V10.6.2, MIT 라이선스)를 사용해 세 개의 태스크가 동시에
동작하는 가장 간단한 RTOS 예제입니다. 별도 설치 없이 프로젝트 안의
Middlewares/FreeRTOS 폴더에 커널 소스가 들어 있습니다.

  태스크        우선순위   하는 일
  -----------  --------  -----------------------------------------------
  ButtonTask      3      큐에서 버튼 이벤트를 기다렸다가 LED 주기를 바꾸고
                         UART로 메시지 출력 (500→250→100→1000 ms 순환)
  LedTask         2      LD4를 토글하고 vTaskDelay(주기)로 쉼
  MonitorTask     1      5초마다 가동 시간, 남은 힙, 각 태스크 스택 여유 출력
  (Idle)          0      할 일이 없을 때 커널이 실행

  커널 객체
  - xButtonQueue : 버튼 인터럽트(ISR) → ButtonTask 로 누른 시각 전달
  - xUartMutex   : 두 태스크가 printf를 동시에 쓰지 않도록 보호

2. 하드웨어
-----------
  - LD4 (녹색 LED)     : PA5
  - B1 (USER 버튼)     : PC13, 하강 에지 인터럽트 (EXTI4_15)
  - USART2 (가상 COM)  : PA2 TX / PA3 RX, 115200 8N1  → ST-LINK USB로 PC에 연결됨
  추가 배선은 필요 없습니다.

3. 실행 방법
------------
  1) STM32CubeIDE: File > Import > General > Existing Projects into Workspace
     루트 폴더 = ...\Projects\NUCLEO-G0B1RE\Examples\FreeRTOS_LED_Button
     ("Copy projects into workspace"는 체크하지 않음)
  2) 빌드(Ctrl+B) 후 FreeRTOS_LED_Button.launch 로 디버그/실행
  3) 터미널 프로그램(Tera Term, PuTTY, CubeIDE Console 등)에서
     STMicroelectronics STLink Virtual COM Port 를 115200 bps 로 엽니다.
  4) LD4가 0.5초 간격으로 깜빡이고, 5초마다 상태가 출력됩니다.
     USER 버튼을 누를 때마다 깜빡임 속도가 바뀌고 메시지가 출력됩니다.

  출력 예)
    === FreeRTOS V10.6.2 on NUCLEO-G0B1RE ===
    [   5000 ms] up | LED 500 ms | presses 0 | free heap 6192 B | stack free ...
    [   7342 ms] Button #1 -> LED period 250 ms

4. 구조상 핵심 포인트
---------------------
  - SysTick(1 ms)을 HAL과 FreeRTOS가 함께 사용합니다.
    stm32g0xx_it.c 의 SysTick_Handler 에서 HAL_IncTick() 과
    xPortSysTickHandler() 를 모두 호출합니다 (스케줄러 시작 후).
  - SVC_Handler, PendSV_Handler 는 FreeRTOS 포트가 제공합니다
    (FreeRTOSConfig.h 의 #define vPortSVCHandler / xPortPendSVHandler).
  - 인터럽트 안에서는 xQueueSendFromISR() 처럼 ...FromISR() 함수만 사용하고,
    portYIELD_FROM_ISR() 로 더 높은 우선순위 태스크로 바로 전환합니다.
  - 태스크 안에서는 HAL_Delay() 대신 vTaskDelay() 를 사용합니다.
    (HAL_Delay 는 CPU를 붙잡고 기다리지만 vTaskDelay 는 CPU를 다른 태스크에 넘김)
  - 오류(스택 넘침, 힙 부족, configASSERT 실패) 시 Error_Handler 에서
    LD4가 매우 빠르게 깜빡입니다.

5. 폴더 구조
------------
  Inc/   main.h, FreeRTOSConfig.h, stm32g0xx_hal_conf.h
  Src/   main.c (태스크·큐·뮤텍스·ISR), stm32g0xx_it.c, stm32g0xx_hal_msp.c,
         syscalls.c, sysmem.c, system_stm32g0xx.c
  Startup/startup_stm32g0b1retx.s
  Middlewares/FreeRTOS/  커널 소스 (tasks.c, queue.c, list.c ...),
         include/, portable/GCC/ARM_CM0/ (Cortex-M0+ 포트),
         portable/MemMang/heap_4.c (동적 메모리)
  Drivers/ (링크 폴더) → 저장소의 공통 HAL 드라이버

6. 실습 과제
------------
  - LedTask 의 우선순위를 ButtonTask 보다 높게 바꾸고 동작 차이를 관찰하세요.
  - 큐 대신 태스크 알림(xTaskNotifyFromISR)으로 버튼 이벤트를 전달해 보세요.
  - MonitorTask 에서 vTaskList() 로 모든 태스크 상태를 출력해 보세요
    (configUSE_STATS_FORMATTING_FUNCTIONS 1 필요).
  - xUartMutex 를 지우고 두 태스크가 동시에 출력하면 어떻게 되는지 확인하세요.
