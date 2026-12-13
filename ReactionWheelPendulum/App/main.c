/*
 * main.c — 리액션 휠 진자
 *
 * 사용법
 *   1. 진자를 아래로 가만히 늘어뜨린 채 전원 ON (또는 리셋) → 이 위치가 기준(theta = pi)
 *   2. KEY 버튼: 시작 (스윙업 → 균형)  /  다시 누르면 정지.  PC 연결 없이도 동작한다
 *      (전원만 있으면 됨: USB 충전기/보조배터리 또는 5V 핀 + 모터용 24V)
 *      균형 중 떨어지면 자동으로 다시 스윙업한다. 고장(FAULT)은 KEY 를 누르면 다시 시작
 *      각도 기준을 다시 잡으려면 진자를 아래로 멈춘 뒤 NRST(리셋) 버튼
 *   3. LED:  천천히 깜빡 = 대기,  빠르게 깜빡 = 스윙업,  켜짐 = 균형,  아주 빠르게 = 고장(FAULT)
 *   4. CSV 로그 (USB 가상 시리얼 /dev/ttyACM0, 그리고 UART PA9 115200):
 *        t_ms,mode,pend_cnt,wheel_cnt,theta_mrad,theta_dot_mrad_s,wheel_rad_s,u_mV
 *      PC 에서 보기:  python3 tools/monitor.py
 *   5. 모니터에서 키 입력 (USB 로 보드에 전달):
 *        s = 시작/정지 (KEY 버튼과 같음),  x = 즉시 정지
 *        p     = 대기 상태에서 균형 제어기 바꾸기 (PID ↔ 상태 피드백). 전원을 켜면 PID
 *        + / - = 대기 상태에서 모터를 TEST_VOLTAGE 로 TEST_PULSE_S 동안 돌리기 (방향 확인용)
 *        h     = 대기 상태에서 +TEST_VOLTAGE 를 x 누를 때까지 계속 (멀티미터 측정용)
 *        d     = 진단: 모터 관련 레지스터와 핀 상태 출력
 *        n     = 노이즈 테스트: 진자를 손으로 아래에 꽉 잡고 실행 (±24V 를 번갈아 2 s)
 *        z     = 지금 위치를 "아래로 늘어진 상태" 로 다시 잡기 (대기 상태, 진자가 아래에 멈춰 있을 때)
 *        i     = 시스템 식별: 진자가 아래에 정지해 있을 때 전압 펄스 + 1 kHz 기록 → PC 로 전송
 *
 * 제어 계산은 TIM6 인터럽트(hw_control_tick)에서 CTRL_TS 마다 실행되고,
 * 이 파일의 while 루프는 버튼/LED/로그만 처리한다.
 */
#include <stdio.h>
#include "main.h"
#include "config.h"
#include "control.h"
#include "hw.h"
#include "usb_cdc.h"

/* ---------------- 제어 주기 인터럽트 (1 kHz) ---------------- */
static volatile float    test_v;        /* 모터 방향 테스트 전압 */
static volatile uint32_t test_ticks;    /* 남은 테스트 주기 수 */

/* 시스템 식별 기록 버퍼 (1 kHz) */
#define ID_BUF 3000U                    /* 최대 기록 개수 (3 s @ 1 kHz) */
#define ID_N   ((uint32_t)(ID_TOTAL_S / CTRL_TS + 0.5f) < ID_BUF ? (uint32_t)(ID_TOTAL_S / CTRL_TS + 0.5f) : ID_BUF)
#define ID_ON  ((uint32_t)(ID_PULSE_S / CTRL_TS + 0.5f))
static int32_t id_pend[ID_BUF], id_wheel[ID_BUF];
static volatile uint32_t id_k;
static volatile bool     id_active;

static volatile uint32_t glitch_count;  /* 물리적으로 불가능한 진자 카운트 점프 횟수 */
static volatile int32_t  glitch_max;    /* 가장 큰 점프 [카운트/ms] */
static int32_t           prev_pc;

/* 노이즈 테스트 */
static volatile uint32_t noise_ticks;
static volatile int32_t  noise_min, noise_max, noise_start;

void hw_control_tick(void)
{
    int32_t pc = hw_pend_count(), wc = hw_wheel_count();
    int32_t jump = pc - prev_pc;
    if (jump < 0) jump = -jump;
    if (jump > PEND_GLITCH_COUNTS) {
        glitch_count++;
        if (jump > glitch_max) glitch_max = jump;
    }
    prev_pc = pc;
    if (noise_ticks > 0U) {             /* 대기 상태에서만 켜짐 (main 루프에서 보장) */
        noise_ticks--;
        if (pc < noise_min) noise_min = pc;
        if (pc > noise_max) noise_max = pc;
    }
    float v = ctrl_step(pc, wc);
    if (noise_ticks > 0U) {
        uint32_t ms = (uint32_t)(NOISE_TIME_S / CTRL_TS) - noise_ticks;
        v = ((ms / 100U) % 2U == 0U) ? NOISE_VOLTAGE : -NOISE_VOLTAGE;
        if (noise_ticks == 1U) v = 0.0f;
    }
    if (test_ticks > 0U) {              /* 대기 상태에서만 켜짐 (main 루프에서 보장) */
        test_ticks--;
        v = (test_ticks > 0U) ? test_v : 0.0f;
    }
    if (id_active) {                    /* 대기 상태에서만 켜짐 (main 루프에서 보장) */
        uint32_t k = id_k;
        if (k < ID_N) {
            id_pend[k]  = pc;
            id_wheel[k] = wc;
            v = (k < ID_ON) ? ID_VOLTAGE : 0.0f;
            id_k = k + 1U;
        } else {
            id_active = false;
            v = 0.0f;
        }
    }
    hw_motor_set_voltage(v);
}

static void id_dump(void)
{
    printf("# ID BEGIN ts_us=%lu v_mV=%ld on=%lu n=%lu pend_cpr=%d wheel_cpr=%d pend_sign=%d wheel_sign=%d\n",
           (unsigned long)(CTRL_TS * 1e6f), (long)(ID_VOLTAGE * 1000.0f), (unsigned long)ID_ON,
           (unsigned long)ID_N, PEND_ENC_CPR, WHEEL_ENC_CPR, PEND_ENC_SIGN, WHEEL_ENC_SIGN);
    for (uint32_t k = 0; k < ID_N; k++) {
        printf("@%lu,%ld,%ld,%ld\n", (unsigned long)k,
               (long)((id_pend[k] - id_pend[0]) * PEND_ENC_SIGN),
               (long)((id_wheel[k] - id_wheel[0]) * WHEEL_ENC_SIGN),
               (long)(k < ID_ON ? ID_VOLTAGE * 1000.0f : 0.0f));
    }
    printf("# ID END\n");
}

/* ---------------- 진단 출력 ---------------- */
static void print_diag(void)
{
    /* PA8(EN) 을 여러 번 읽어서 실제 HIGH 비율 = PWM 듀티 추정 */
    uint32_t high = 0;
    for (uint32_t i = 0; i < 20000U; i++) high += (GPIOA->IDR >> 8) & 1U;
    printf("# DIAG TIM1 CR1=%04lx CCMR1=%08lx CCER=%04lx BDTR=%08lx ARR=%lu CCR1=%lu\n",
           (unsigned long)TIM1->CR1, (unsigned long)TIM1->CCMR1, (unsigned long)TIM1->CCER,
           (unsigned long)TIM1->BDTR, (unsigned long)TIM1->ARR, (unsigned long)TIM1->CCR1);
    printf("# DIAG PA MODER=%08lx AFRH=%08lx  PB MODER=%08lx ODR=%04lx IDR=%04lx  APB2ENR=%08lx\n",
           (unsigned long)GPIOA->MODER, (unsigned long)GPIOA->AFR[1], (unsigned long)GPIOB->MODER,
           (unsigned long)GPIOB->ODR, (unsigned long)GPIOB->IDR, (unsigned long)RCC->APB2ENR);
    printf("# DIAG EN(PA8) high %lu.%lu%%  SEP(PB13)=%lu PH(PB12)=%lu FUT(PB14)=%lu\n",
           (unsigned long)(high / 200U), (unsigned long)((high / 20U) % 10U),
           (unsigned long)((GPIOB->IDR >> 13) & 1U), (unsigned long)((GPIOB->IDR >> 12) & 1U),
           (unsigned long)((GPIOB->IDR >> 14) & 1U));
}

/* ---------------- 메인 루프 도우미 ---------------- */
static void set_running(bool on)
{
    __disable_irq();
    ctrl_set_enabled(on);
    hw_motor_enable(on);
    __enable_irq();
}

/* 시작/정지. 시작할 때 어떤 제어기와 게인인지 로그에 남긴다 */
static void print_law(void)
{
    if (ctrl_get_status().law == LAW_PID) {
        printf("# CTRL PID P=%ld I=%ld D=%ld N=%ld KW=%ld/1000 I_LIMIT=%ld mV Ts=%ld us\n",
               (long)PID_P, (long)PID_I, (long)PID_D, (long)PID_N, (long)(PID_KW * 1000.0f + 0.5f),
               (long)(PID_I_LIMIT * 1000.0f), (long)(CTRL_TS * 1e6f + 0.5f));
    } else {
        printf("# CTRL STATE_FB\n");
    }
}

static void start_stop(bool on)
{
    set_running(on);
    printf("# %s\n", on ? "START" : "STOP");
    if (on) print_law();
}

/* KEY 버튼: 20 ms 동안 같은 값이어야 인정 (채터링, 모터 노이즈로 잘못 눌리는 것 방지).
 * 새로 눌린 순간에만 true */
static bool key_pressed_event(uint32_t now)
{
    static bool     raw_prev, stable;
    static uint32_t raw_time;
    bool raw = hw_key_pressed();
    if (raw != raw_prev) {
        raw_prev = raw;
        raw_time = now;
    }
    if (raw != stable && now - raw_time >= 20U) {
        stable = raw;
        return stable;
    }
    return false;
}

static const char *fault_text(ctrl_fault_t f)
{
    switch (f) {
    case FAULT_WHEEL_OVERSPEED: return "wheel overspeed";
    case FAULT_RETRY:           return "fell too many times in a row";
    case FAULT_LOST_REF:        return "pendulum did not move as expected - held by hand, or angle reference lost? press z (or reset) when hanging";
    default:                    return "unknown";
    }
}

static ctrl_status_t read_status(void)
{
    __disable_irq();
    ctrl_status_t st = ctrl_get_status();
    __enable_irq();
    return st;
}

static void update_led(ctrl_mode_t mode, uint32_t now)
{
    switch (mode) {
    case CTRL_IDLE:    hw_led((now / 500U) % 2U == 0U); break;   /* 1 Hz */
    case CTRL_SWINGUP: hw_led((now / 100U) % 2U == 0U); break;   /* 5 Hz */
    case CTRL_BALANCE: hw_led(true);                    break;
    default:           hw_led((now / 30U) % 2U == 0U);  break;   /* 고장 */
    }
}

/* ---------------- 엔코더 테스트 모드 (UART 없이 LED로 확인) ----------------
 * KEY 를 누른 채로 리셋하면 들어온다. 모터는 절대 켜지 않는다.
 *   진입 확인 : KEY 를 누르고 있는 동안 LED 계속 켜짐 → 떼면 테스트 시작
 *   기본      : 진자 각도 표시   (KEY 를 뗀 순간 위치 기준)
 *   KEY 누름  : 휠 각도 표시     (KEY 누른 순간 위치 기준)
 *   LED 켜짐  = +방향으로 30도 이상,  LED 꺼짐 = -방향으로 30도 이상
 *   기준 근처 = 1초에 한 번 "짧게 깜빡" (대기 상태의 0.5초 깜빡임과 다름)
 *              엔코더 펄스가 들어오는 동안에는 이 깜빡임이 빠르게 떨림 → 신호 들어오는지 확인용
 */
static void encoder_test_mode(void)
{
    const int32_t pend_30deg  = PEND_ENC_CPR  / 12;
    const int32_t wheel_30deg = WHEEL_ENC_CPR / 12;
    bool key_prev = false;

    hw_led(true);
    while (hw_key_pressed()) { }                       /* 리셋할 때 누른 KEY 를 뗄 때까지 LED 켜짐 */
    HAL_Delay(50);
    printf("\n# ENCODER TEST MODE\n");

    int32_t pend0 = hw_pend_count();
    int32_t wheel0 = hw_wheel_count();
    int32_t last_count = 0;
    uint32_t last_change = 0;

    while (1) {
        uint32_t now = HAL_GetTick();
        bool key = hw_key_pressed();
        if (key && !key_prev) wheel0 = hw_wheel_count();   /* 누르는 순간 휠 기준 다시 잡기 */
        key_prev = key;

        int32_t count = key ? hw_wheel_count() : hw_pend_count();
        int32_t d   = key ? (count - wheel0) * WHEEL_ENC_SIGN
                          : (count - pend0)  * PEND_ENC_SIGN;
        int32_t lim = key ? wheel_30deg : pend_30deg;

        if (count != last_count) { last_count = count; last_change = now; }
        bool moving = (now - last_change) < 100U;

        if (d > lim)       hw_led(true);
        else if (d < -lim) hw_led(false);
        else if (moving)   hw_led((now / 40U) % 2U == 0U);    /* 펄스 들어오는 중: 빠른 떨림 */
        else               hw_led((now % 1000U) < 80U);       /* 정지: 1초에 한 번 짧게 */

        static uint32_t log_time;
        if (now - log_time >= LOG_PERIOD_MS) {
            log_time = now;
            printf("%lu,%d,%ld,%ld,0,0,0,0\n", (unsigned long)now, -1,
                   (long)hw_pend_count(), (long)hw_wheel_count());
        }
    }
}

int main(void)
{
    if (mx_system_init() != SYSTEM_OK) {
        while (1) { }
    }

    hw_init();
    usb_cdc_init();
    HAL_Delay(300);                                    /* 전원 안정화. 진자는 가만히! */
    if (hw_key_pressed()) encoder_test_mode();         /* KEY 누른 채 리셋 → 테스트 모드 */
    ctrl_init(hw_pend_count(), hw_wheel_count());
    prev_pc = hw_pend_count();
    hw_control_timer_start();

    printf("\n# Reaction wheel pendulum ready. Press KEY to start.\n");

    bool running = false;
    bool testing = false;
    bool holding = false;
    bool identifying = false;
    bool noise_testing = false;
    uint32_t glitch_at_start = 0;
    bool fault_reported = false;
    bool faulted = false;               /* 고장으로 멈춘 상태 (LED 표시용). 다시 시작하거나 x 를 누르면 해제 */
    uint32_t glitch_reported = 0;
    uint32_t log_time = 0;
    ctrl_mode_t mode_prev = CTRL_IDLE;

    while (1) {
        uint32_t now = HAL_GetTick();

        /* 버튼: 눌릴 때마다 시작/정지 전환. 테스트 중이면 먼저 정지 */
        if (key_pressed_event(now)) {
            if (testing || identifying || noise_testing) {
                test_ticks = 0;
                noise_ticks = 0;
                id_active = false;
                holding = false;
                running = false;
            } else {
                running = !running;
            }
            faulted = false;
            start_stop(running);
        }

        /* USB 로 들어온 명령 */
        uint8_t c;
        while (usb_cdc_read(&c)) {
            if (c == 's') {
                test_ticks = 0;
                running = !running;
                faulted = false;
                start_stop(running);
            } else if (c == 'x') {
                faulted = false;
                noise_ticks = 0;
                running = false;
                holding = false;
                id_active = false;
                test_ticks = 0;
                set_running(false);
                printf("# STOP\n");
            } else if ((c == '+' || c == '-') && !running && !testing) {
                test_v = (c == '+') ? TEST_VOLTAGE : -TEST_VOLTAGE;
                hw_motor_enable(true);
                testing = true;
                test_ticks = (uint32_t)(TEST_PULSE_S / CTRL_TS);
                printf("# MOTOR TEST %c%ld mV\n", c, (long)(TEST_VOLTAGE * 1000.0f));
            } else if (c == 'i' && !running && !testing && !identifying) {
                hw_motor_enable(true);
                HAL_Delay(2);                                   /* DRV8874 깨어나는 시간 (최대 1 ms) */
                id_k = 0;
                identifying = true;
                id_active = true;
                printf("# ID RUN %ld mV for %ld ms\n", (long)(ID_VOLTAGE * 1000.0f), (long)(ID_PULSE_S * 1000.0f));
            } else if (c == 'n' && !running && !testing && !identifying && !noise_testing) {
                hw_motor_enable(true);
                HAL_Delay(2);
                __disable_irq();
                noise_start = noise_min = noise_max = hw_pend_count();
                glitch_at_start = glitch_count;
                noise_ticks = (uint32_t)(NOISE_TIME_S / CTRL_TS);
                __enable_irq();
                noise_testing = true;
                printf("# NOISE TEST: +-%ld mV, %ld ms (hold pendulum still!)\n",
                       (long)(NOISE_VOLTAGE * 1000.0f), (long)(NOISE_TIME_S * 1000.0f));
            } else if (c == 'z' && !running && !testing && !identifying) {
                __disable_irq();
                ctrl_rezero(hw_pend_count());
                __enable_irq();
                printf("# REZERO: 지금 위치 = 아래 (theta = 180 deg)\n");
            } else if (c == 'p' && !running) {
                __disable_irq();
                ctrl_select_law(ctrl_get_status().law == LAW_PID ? LAW_STATE_FB : LAW_PID);
                __enable_irq();
                print_law();
            } else if (c == 'd') {
                print_diag();
            } else if (c == 'h' && !running && !testing) {
                test_v = TEST_VOLTAGE;
                hw_motor_enable(true);
                testing = holding = true;
                test_ticks = 1000U;
                printf("# MOTOR HOLD +%ld mV (x = stop)\n", (long)(TEST_VOLTAGE * 1000.0f));
            }
        }
        if (holding && test_ticks < 500U) test_ticks = 1000U;     /* x 누를 때까지 계속 */
        if (noise_testing && noise_ticks == 0U) {
            noise_testing = false;
            if (!running) hw_motor_enable(false);
            HAL_Delay(50);
            int32_t end = hw_pend_count();
            printf("# NOISE RESULT: pend count start %ld end %ld (change %ld), range %ld..%ld, jumps %lu\n",
                   (long)noise_start, (long)end, (long)(end - noise_start),
                   (long)(noise_min - noise_start), (long)(noise_max - noise_start),
                   (unsigned long)(glitch_count - glitch_at_start));
        }
        if (identifying && !id_active) {
            if (!running) hw_motor_enable(false);
            identifying = false;
            id_dump();
        }

        /* 드라이버 고장 신호는 모터가 켜져 있을 때 항상 알림 */
        if ((testing || running) && hw_motor_fault()) {
            if (!fault_reported) printf("# DRV8874 nFAULT = LOW (driver fault)\n");
            fault_reported = true;
        } else {
            fault_reported = false;
        }
        if (testing && test_ticks == 0U) {
            testing = false;
            if (!running) hw_motor_enable(false);
        }

        ctrl_status_t st = read_status();
        if (glitch_count != glitch_reported) {
            glitch_reported = glitch_count;
            printf("# ENCODER JUMP x%lu (max %ld counts in 1 ms)\n",
                   (unsigned long)glitch_reported, (long)glitch_max);
        }

        /* 안전: 드라이버 고장이거나 제어기가 FAULT 면 모터 끔 */
        if (running && (hw_motor_fault() || st.mode == CTRL_FAULT)) {
            hw_motor_enable(false);
            printf("# FAULT (%s)\n", hw_motor_fault() ? "DRV8874 nFAULT"
                   : fault_text(st.fault));
            running = false;
            faulted = true;
            set_running(false);
        }

        if (running && mode_prev == CTRL_BALANCE && st.mode == CTRL_SWINGUP) {
            printf("# FELL - swinging up again\n");
        }
        mode_prev = st.mode;

        update_led(faulted ? CTRL_FAULT : st.mode, now);

        if (now - log_time >= LOG_PERIOD_MS) {
            log_time = now;
            printf("%lu,%d,%ld,%ld,%ld,%ld,%ld,%ld\n",
                   (unsigned long)now, (int)st.mode,
                   (long)hw_pend_count(), (long)hw_wheel_count(),
                   (long)(st.theta * 1000.0f), (long)(st.theta_dot * 1000.0f),
                   (long)st.wheel_speed, (long)(st.u * 1000.0f));
        }
    }
}
