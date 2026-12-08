FreeRTOS_Mutex  —  NUCLEO-G0B1RE용 FreeRTOS 뮤텍스 비교 예제
=====================================================================

1. 개요
-------
우선순위가 같은 두 태스크가 UART 하나를 같이 씁니다.
  - Task1 : '1' 을 20번 출력하고 줄바꿈
  - Task0 : '0' 을 20번 출력하고 줄바꿈
글자 하나를 보낼 때마다 vTaskDelay(10 ms)로 쉬기 때문에 한 줄에 약 200 ms가 걸리고,
그 사이에 스케줄러가 다른 태스크로 CPU를 넘깁니다.

  뮤텍스 OFF (시작 상태)             뮤텍스 ON (B1을 한 번 누름)
  -------------------------------   ------------------------------
  1010101010101010101010101010101010101010      11111111111111111111
                                                00000000000000000000
  (두 줄이 한 글자씩 섞임                       11111111111111111111
   = 경쟁 상태, race condition)                 00000000000000000000

USER 버튼(B1)을 누를 때마다 뮤텍스 사용 여부가 바뀝니다 (다시 빌드할 필요 없음).
LD4 켜짐 = 뮤텍스 ON, LD4 꺼짐 = 뮤텍스 OFF.

  태스크        우선순위   하는 일
  -----------  --------  -----------------------------------------------
  ButtonTask      3      버튼을 기다렸다가 뮤텍스 ON/OFF 전환, LED 표시, 안내 줄 출력
  Task1           2      PrintTask('1') : 한 줄 출력 → 300 ms 쉼 → 반복
  Task0           2      PrintTask('0') : 한 줄 출력 → 300 ms 쉼 → 반복
  (Idle)          0      할 일이 없을 때 커널이 실행

  커널 객체
  - xUartMutex : UART 를 "한 줄 단위"로 보호 (FreeRTOS_LED_Button 의 log_printf 와 같은 방식)
  - xButtonSem : 버튼 인터럽트(ISR) → ButtonTask 깨우기 (바이너리 세마포어)

2. 하드웨어
-----------
  - LD4 (녹색 LED)     : PA5   (뮤텍스 사용 여부 표시)
  - B1 (USER 버튼)     : PC13, 하강 에지 인터럽트 (EXTI4_15)
  - USART2 (가상 COM)  : PA2 TX / PA3 RX, 115200 8N1  → ST-LINK USB로 PC에 연결됨
  추가 배선은 필요 없습니다.

3. 실행 방법
------------
  1) STM32CubeIDE: File > Import > General > Existing Projects into Workspace
     루트 폴더 = ...\Projects\NUCLEO-G0B1RE\Examples\FreeRTOS_Mutex
     ("Copy projects into workspace"는 체크하지 않음)
  2) 빌드(Ctrl+B) 후 FreeRTOS_Mutex.launch 로 디버그/실행
  3) 터미널 프로그램(Tera Term, PuTTY, CubeIDE Console 등)에서
     STMicroelectronics STLink Virtual COM Port 를 115200 bps 로 엽니다.
  4) 먼저 뮤텍스 OFF 상태의 섞인 출력을 보고, B1을 눌러 ON 상태와 비교합니다.
     처음부터 ON 으로 시작하려면 main.c 의 USE_MUTEX_AT_START 를 1로 바꿉니다.

  출력 예)
    === FreeRTOS V10.6.2 mutex demo ===
    Press B1 to switch the mutex ON / OFF. Now: mutex OFF

    1010101010101010101010101010101010101010

    1010101010101010101010101010101010101010

    ----- [B1] mutex ON  -----
    11111111111111111111
    00000000000000000000
    11111111111111111111

  (버튼을 누른 순간 진행 중이던 한 줄은 섞여서 나올 수 있습니다.)

4. 구조상 핵심 포인트
---------------------
  - 공유 자원(UART)을 여러 태스크가 쓰면, 한 태스크가 "한 덩어리"를 다 보내기 전에
    다른 태스크가 끼어들 수 있습니다. 이것이 경쟁 상태(race condition)입니다.
  - print_line_with_mutex() 는 xSemaphoreTake(xUartMutex) → 한 줄 출력 →
    xSemaphoreGive(xUartMutex) 순서입니다. 뮤텍스를 가진 태스크가 vTaskDelay 로 잠들어도
    다른 태스크는 Take 에서 Blocked 되므로 줄이 섞이지 않습니다.
  - FreeRTOS_LED_Button 의 log_printf() 는 100 ms 타임아웃을 썼지만, 여기서는 한 줄에
    200 ms 가 걸리므로 portMAX_DELAY 로 기다립니다. (100 ms 로 바꾸면 줄이 빠집니다.)
  - uart_putc() 는 글자 하나를 보낼 동안만 PRIMASK 로 인터럽트를 막습니다.
    "글자 하나"는 항상 온전하지만 "줄 전체"는 보호되지 않는다는 점을 비교해 보세요.
    → 보호 범위(임계 구역의 크기)를 정하는 것이 동기화 설계의 핵심입니다.
  - 뮤텍스는 Take 한 태스크가 반드시 Give 해야 하며, 우선순위 상속 기능이 있습니다.
  - SysTick(1 ms)을 HAL과 FreeRTOS가 함께 사용합니다 (stm32g0xx_it.c 참고).

5. 폴더 구조
------------
  Inc/   main.h, FreeRTOSConfig.h, stm32g0xx_hal_conf.h
  Src/   main.c (태스크·뮤텍스·ISR·UART 출력), stm32g0xx_it.c, stm32g0xx_hal_msp.c,
         syscalls.c, sysmem.c, system_stm32g0xx.c
  Startup/startup_stm32g0b1retx.s
  Middlewares/FreeRTOS/  커널 소스, portable/GCC/ARM_CM0/, portable/MemMang/heap_4.c
  Drivers/ (링크 폴더) → 저장소의 공통 HAL 드라이버

6. 실습 과제
------------
  - print_line() 에서 vTaskDelay 줄을 지우면 뮤텍스 OFF 출력이 어떻게 섞이나요?
    (힌트: 같은 우선순위끼리는 1 ms 틱마다 교대(time slicing), 한 글자 전송은 약 87 us)
  - print_line_with_mutex() 의 타임아웃을 pdMS_TO_TICKS(100) 으로 바꾸고 결과를 설명하세요.
  - xSemaphoreGive 를 일부러 빠뜨리면 어떤 일이 생기는지 확인하세요.
  - Task0 의 우선순위를 3으로 올리면 뮤텍스 OFF / ON 출력이 각각 어떻게 바뀌는지 관찰하세요.
