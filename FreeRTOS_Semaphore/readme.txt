FreeRTOS_Semaphore  —  NUCLEO-G0B1RE용 FreeRTOS 세마포어 예제
=====================================================================

1. 개요
-------
FreeRTOS_LED_Button 예제를 조금 바꿔서 세마포어 세 종류를 한 번에 써 봅니다.
커널(V10.6.2, MIT 라이선스)은 프로젝트 안 Middlewares/FreeRTOS 폴더에 들어 있습니다.

  종류                  객체          용도
  -------------------  -----------  ----------------------------------------------
  바이너리 세마포어      xButtonSem    버튼 인터럽트(ISR) → ButtonTask 깨우기 (동기화)
  카운팅 세마포어        xSlotSem      자리가 2개뿐인 공유 자원을 Worker 3개가 나눠 씀
  뮤텍스                xUartMutex    printf(UART)를 한 번에 한 태스크만 쓰도록 보호

  태스크        우선순위   하는 일
  -----------  --------  -----------------------------------------------
  ButtonTask      3      xButtonSem 을 기다리다가 버튼이 눌리면 LED 속도 변경
                         (500 ↔ 100 ms) + 남은 자리 수 출력
  LedTask         2      LD4 토글, vTaskDelay(주기)
  Worker1~3       1      같은 함수(WorkerTask)를 서로 다른 인자로 실행
                         대기 → 자리 얻기(Take) → 작업(vTaskDelay) → 반납(Give) → 휴식
                         Worker1: 작업 1500 ms / 휴식 500 ms
                         Worker2: 작업 1000 ms / 휴식 700 ms
                         Worker3: 작업 2000 ms / 휴식 300 ms
  (Idle)          0      할 일이 없을 때 커널이 실행

2. 하드웨어
-----------
  - LD4 (녹색 LED)     : PA5
  - B1 (USER 버튼)     : PC13, 하강 에지 인터럽트 (EXTI4_15)
  - USART2 (가상 COM)  : PA2 TX / PA3 RX, 115200 8N1  → ST-LINK USB로 PC에 연결됨
  추가 배선은 필요 없습니다.

3. 실행 방법
------------
  1) STM32CubeIDE: File > Import > General > Existing Projects into Workspace
     루트 폴더 = ...\Projects\NUCLEO-G0B1RE\Examples\FreeRTOS_Semaphore
     ("Copy projects into workspace"는 체크하지 않음)
  2) 빌드(Ctrl+B) 후 FreeRTOS_Semaphore.launch 로 디버그/실행
  3) 터미널 프로그램(Tera Term, PuTTY, CubeIDE Console 등)에서
     STMicroelectronics STLink Virtual COM Port 를 115200 bps 로 엽니다.
  4) Worker 들이 자리를 얻고(IN) 반납(OUT)하는 로그가 계속 출력됩니다.
     "in use" 값이 절대 2를 넘지 않는 것을 확인하세요.
     USER 버튼을 누르면 LED 속도가 바뀌고 "** Button" 줄이 출력됩니다.

  출력 예)
    === FreeRTOS V10.6.2 semaphore demo ===
    [      0 ms] Worker1 waits     (free 2)
    [      0 ms] Worker1 IN  -> in use 1/2
    [      0 ms] Worker2 waits     (free 1)
    [      0 ms] Worker2 IN  -> in use 2/2
    [      0 ms] Worker3 waits     (free 0)      ← 자리가 없어 Blocked
    [   1000 ms] Worker2 OUT -> in use 1/2
    [   1000 ms] Worker3 IN  -> in use 2/2      ← Give 하자마자 Worker3가 깨어남
    [   3412 ms] ** Button #1 -> LED 100 ms | free slots 0/2

4. 구조상 핵심 포인트
---------------------
  - 바이너리 세마포어는 "빈(0)" 상태로 만들어집니다 (xSemaphoreCreateBinary).
    ISR 이 xSemaphoreGiveFromISR() 로 1을 만들면 Take 하던 태스크가 깨어납니다.
    값을 전달할 필요 없이 "일이 생겼다"만 알릴 때 큐보다 가볍습니다.
    (값은 0/1 뿐이라, 태스크가 처리하기 전에 여러 번 Give 해도 한 번으로 합쳐집니다.)
  - 카운팅 세마포어 xSemaphoreCreateCounting(최대값, 초기값) = (2, 2):
    Take 하면 1 감소, Give 하면 1 증가, 0이면 Take 하는 태스크는 Blocked.
    uxSemaphoreGetCount() 로 현재 남은 자리를 볼 수 있습니다.
  - 뮤텍스는 "가져간 태스크가 반드시 돌려주는" 열쇠이고 우선순위 상속 기능이 있습니다.
    ISR 에서는 쓸 수 없습니다. 신호 전달(ISR→태스크)에는 세마포어, 공유 자원 보호에는 뮤텍스.
  - 같은 함수를 여러 태스크로 만들 때 xTaskCreate 의 네 번째 인자(pvParameters)로
    각자 다른 설정 구조체를 넘깁니다.
  - SysTick(1 ms)을 HAL과 FreeRTOS가 함께 사용합니다 (stm32g0xx_it.c 참고).
  - 오류(스택 넘침, 힙 부족, configASSERT 실패) 시 Error_Handler 에서
    LD4가 매우 빠르게 깜빡입니다.

5. 폴더 구조
------------
  Inc/   main.h, FreeRTOSConfig.h, stm32g0xx_hal_conf.h
  Src/   main.c (세마포어·태스크·ISR), stm32g0xx_it.c, stm32g0xx_hal_msp.c,
         syscalls.c, sysmem.c, system_stm32g0xx.c
  Startup/startup_stm32g0b1retx.s
  Middlewares/FreeRTOS/  커널 소스, portable/GCC/ARM_CM0/, portable/MemMang/heap_4.c
  Drivers/ (링크 폴더) → 저장소의 공통 HAL 드라이버

6. 실습 과제
------------
  - NUM_SLOTS 를 1로 바꾸면 카운팅 세마포어가 어떤 동작이 되는지 설명해 보세요.
  - Worker 를 하나 더 추가해 보세요 (workerParams 배열에 한 줄 추가).
  - WorkerTask 의 xSemaphoreTake 타임아웃을 portMAX_DELAY 대신 500 ms 로 바꾸고,
    자리를 못 얻었을 때 "timeout" 을 출력하도록 만들어 보세요.
  - 바이너리 세마포어 대신 태스크 알림(vTaskNotifyGiveFromISR / ulTaskNotifyTake)으로
    같은 동작을 구현해 보세요.
