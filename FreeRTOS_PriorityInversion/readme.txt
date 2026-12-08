FreeRTOS_PriorityInversion  —  NUCLEO-G0B1RE용 우선순위 역전 / 우선순위 상속 예제
=====================================================================

1. 개요
-------
FreeRTOS_LED_Button 예제의 구조를 바탕으로, 우선순위가 다른 태스크 3개가 공유 자원
하나(잠금 lock 으로 보호)를 두고 동작할 때 생기는 "우선순위 역전(priority inversion)"을
UART 로그로 보여 줍니다. PB3 에 연결한 스위치를 누르면 잠금이 뮤텍스(우선순위 상속)로
바뀌어 문제가 해결되는 모습을 비교할 수 있습니다.

  태스크        우선순위   하는 일
  -----------  --------  ---------------------------------------------------------
  H HighTask      3      잠금이 필요한 급한 일. 500 ms 안에 잠금을 얻어야 함(마감 시간)
  M MediumTask    2      잠금과 상관없는 긴 일 (CPU 1000 ms)
  L LowTask       1      잠금을 잡고 300 ms 동안 일함. 3초마다 실험 1회(cycle)를 시작
  (Idle)          0

  한 번의 실험(cycle) 순서
    1) L 이 잠금을 잡는다
    2) H 가 깨어나 잠금을 요청 → L 이 가지고 있으므로 H 는 Blocked
    3) M 이 깨어난다 (잠금은 필요 없음)

  잠금 = 바이너리 세마포어 (상속 없음, 시작 상태, LD4 꺼짐)
    M(2) 가 L(1) 보다 높으므로 M 이 1000 ms 일을 먼저 다 해 버림 → L 은 잠금을 못 놓음
    → H(3) 는 자기보다 낮은 M 이 끝날 때까지 기다림 = 우선순위 역전
    → H 대기 시간 약 1300 ms, 마감 시간(500 ms) 초과

  잠금 = 뮤텍스 (우선순위 상속, 스위치를 누른 뒤, LD4 켜짐)
    H 가 L 의 뮤텍스를 기다리는 동안 L 의 우선순위가 H 와 같은 3 으로 올라감
    → M(2) 이 L 을 밀어내지 못함 → L 이 300 ms 만에 끝내고 뮤텍스 반납 (우선순위 1로 복귀)
    → H 대기 시간 약 300 ms, 마감 시간 안에 처리. M 은 그다음에 실행

2. 하드웨어
-----------
  - 스위치 : PB3 (Arduino D3) ── 스위치 ── GND   (내부 풀업 사용, 누르면 Low)
             스위치가 없으면 보드의 파란 USER 버튼 B1(PC13)도 같은 기능을 합니다.
  - LD4 (녹색 LED) : PA5   켜짐 = 우선순위 상속 ON (뮤텍스), 꺼짐 = OFF (바이너리 세마포어)
  - USART2 (가상 COM) : PA2 TX / PA3 RX, 115200 8N1 → ST-LINK USB로 PC에 연결됨

3. 실행 방법
------------
  1) STM32CubeIDE: File > Import > General > Existing Projects into Workspace
     루트 폴더 = ...\Projects\NUCLEO-G0B1RE\Examples\FreeRTOS_PriorityInversion
     ("Copy projects into workspace"는 체크하지 않음)
  2) 빌드(Ctrl+B) 후 FreeRTOS_PriorityInversion.launch 로 디버그/실행
  3) 터미널 프로그램에서 STLink Virtual COM Port 를 115200 bps 로 엽니다.
  4) 3초마다 실험이 반복됩니다. 먼저 역전 상황을 확인하고, PB3 스위치를 눌러
     다음 cycle 부터 상속이 적용된 결과와 비교하세요. 다시 누르면 원래대로 돌아갑니다.

  출력 예) (시간 값은 대략)
    ===== cycle 1 : lock = BINARY SEMAPHORE (no inheritance) =====
    [  3000] L(1): took the lock, starts a 300 ms job
    [  3005] H(3): needs the lock -> Blocked (L has it)
    [  3010] L(1): back to work, H is waiting for my lock
    [  3015] M(2): woke up, 1000 ms job (does not use the lock)
    [  3270] M(2): working  250 / 1000 ms
    ...
    [  4030] M(2): finished
    [  4335] L(1): job done, gives the lock
    [  4340] H(3): got the lock after 1335 ms  -> DEADLINE (500 ms) MISSED! priority inversion

    *** switch pressed: priority inheritance ON ***
    ===== cycle 3 : lock = MUTEX (priority inheritance ON) =====
    [ 10500] L(1): took the lock, starts a 300 ms job
    [ 10505] H(3): needs the lock -> Blocked (L has it)
    [ 10510] L(3): back to work, H is waiting for my lock      ← L 이 우선순위 3을 상속
    [ 10815] L(3): job done, gives the lock
    [ 10820] H(3): got the lock after 315 ms  -> OK (deadline 500 ms)
    [ 10825] M(2): woke up, 1000 ms job (does not use the lock)
    ...

4. 구조상 핵심 포인트
---------------------
  - 우선순위 역전: 높은 태스크(H)가 낮은 태스크(L)가 가진 자원을 기다리는 동안,
    자원과 상관없는 중간 태스크(M)가 L 을 밀어내서 H 가 사실상 M 보다 늦게 실행되는 현상.
    (1997년 화성 탐사선 Mars Pathfinder 의 반복 리셋 원인으로 유명)
  - 우선순위 상속: 뮤텍스를 가진 태스크의 우선순위를, 그 뮤텍스를 기다리는 가장 높은
    태스크의 우선순위로 잠시 올려 주는 기능. FreeRTOS 의 뮤텍스(xSemaphoreCreateMutex)에만
    있고, 바이너리/카운팅 세마포어에는 없습니다.
  - L 의 로그에 출력되는 L(1) / L(3) 은 uxTaskPriorityGet(NULL) 로 읽은 "현재" 우선순위입니다.
  - burn_cpu() 는 실제로 CPU 를 쓰는 일을 흉내 냅니다 (vTaskDelay 는 CPU 를 양보하므로
    역전이 생기지 않음). 시작할 때 calibrate_cpu() 로 1 ms 당 루프 횟수를 잽니다.
  - 실험을 재현하기 쉽도록 L 이 xTaskNotifyGive() 로 H 와 M 을 깨웁니다.
    (실제 시스템에서는 인터럽트·타이머 등으로 우연히 이 순서가 생깁니다.)
  - 로그 출력은 vTaskSuspendAll()/xTaskResumeAll() 로 보호합니다. 뮤텍스로 보호하면
    로그용 뮤텍스 자체의 우선순위 상속이 실험 결과를 바꾸기 때문입니다.
  - 스위치 인터럽트(EXTI2_3)는 모드 플래그만 바꾸고, 실제 적용은 다음 cycle 부터입니다.

5. 폴더 구조
------------
  Inc/   main.h (핀 정의), FreeRTOSConfig.h, stm32g0xx_hal_conf.h
  Src/   main.c (H·M·L 태스크, 잠금 2종, 스위치 콜백), stm32g0xx_it.c (EXTI2_3, EXTI4_15),
         stm32g0xx_hal_msp.c, syscalls.c, sysmem.c, system_stm32g0xx.c
  Startup/startup_stm32g0b1retx.s
  Middlewares/FreeRTOS/  커널 소스, portable/GCC/ARM_CM0/, portable/MemMang/heap_4.c
  Drivers/ (링크 폴더) → 저장소의 공통 HAL 드라이버

6. 실습 과제
------------
  - MEDIUM_JOB_MS 를 3000 으로 늘리면 상속 OFF 일 때 H 의 대기 시간이 어떻게 되나요?
    (역전 시간이 M 의 작업 시간에 따라 "끝없이" 늘어날 수 있다는 점을 확인)
  - M 의 우선순위를 4 로 올리면 상속 ON 에서도 H 가 늦어집니다. 왜일까요?
  - 상속 대신 "L 이 잠금을 잡는 동안 vTaskPrioritySet() 으로 직접 우선순위를 3으로 올리는"
    방법(우선순위 천장, priority ceiling)을 구현해 보세요.
  - LOW_JOB_MS 를 600 으로 늘리면 상속 ON 이어도 마감 시간을 넘깁니다. 무엇을 바꿔야 할까요?
