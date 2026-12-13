/*
 * hw.c — 보드 하드웨어 초기화와 입출력 (LL 드라이버 사용)
 * 핀 배치는 hw.h 표 참고. 타이머 클럭 = 144 MHz (APB 분주 1).
 */
#include "hw.h"
#include "config.h"
#include "usb_cdc.h"

#include "stm32c5xx_ll_bus.h"
#include "stm32c5xx_ll_gpio.h"
#include "stm32c5xx_ll_rcc.h"
#include "stm32c5xx_ll_tim.h"
#include "stm32c5xx_ll_usart.h"

#define TIM_CLK_HZ   144000000UL
#define PCLK2_HZ     144000000UL

#define PWM_ARR      (TIM_CLK_HZ / PWM_FREQ_HZ - 1U)

/* ---------------- GPIO 도우미 ---------------- */
static void gpio_af(GPIO_TypeDef *port, uint32_t pin, uint32_t af, uint32_t pull)
{
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_ALTERNATE);
    LL_GPIO_SetPinPull(port, pin, pull);
    LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_HIGH);
    if (pin <= LL_GPIO_PIN_7) LL_GPIO_SetAFPin_0_7(port, pin, af);
    else                      LL_GPIO_SetAFPin_8_15(port, pin, af);
}

static void gpio_out(GPIO_TypeDef *port, uint32_t pin, uint32_t type, bool initial_high)
{
    if (initial_high) LL_GPIO_SetOutputPin(port, pin);
    else              LL_GPIO_ResetOutputPin(port, pin);
    LL_GPIO_SetPinOutputType(port, pin, type);
    LL_GPIO_SetPinSpeed(port, pin, LL_GPIO_SPEED_FREQ_LOW);
    LL_GPIO_SetPinPull(port, pin, LL_GPIO_PULL_NO);
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_OUTPUT);
}

static void gpio_in(GPIO_TypeDef *port, uint32_t pin, uint32_t pull)
{
    LL_GPIO_SetPinPull(port, pin, pull);
    LL_GPIO_SetPinMode(port, pin, LL_GPIO_MODE_INPUT);
}

/* ---------------- 엔코더 ---------------- */
/* 입력 디지털 필터: 신호가 "필터 시간" 동안 같은 값을 유지해야 엣지로 인정 → 짧은 노이즈 무시
 *   진자 (TIM2): fDTS = 144/4 = 36 MHz, FDIV32_N8 → 8 / (36 MHz / 32) ≈ 7.1 us
 *                최고 속도(약 20 rad/s)에서도 A/B 엣지 간격 약 38 us 라 여유 있음
 *   휠   (TIM5): fDTS = 144 MHz,       FDIV32_N8 → 1.8 us  (24V 최고 속도에서 엣지 간격 약 16 us) */
static void encoder_init(TIM_TypeDef *tim, uint32_t clock_div)
{
    LL_TIM_SetClockDivision(tim, clock_div);
    LL_TIM_SetPrescaler(tim, 0);
    LL_TIM_SetAutoReload(tim, 0xFFFFFFFFUL);                 /* 32bit 전체 사용 */
    LL_TIM_IC_SetActiveInput(tim, LL_TIM_CHANNEL_CH1, LL_TIM_ACTIVEINPUT_DIRECT);
    LL_TIM_IC_SetActiveInput(tim, LL_TIM_CHANNEL_CH2, LL_TIM_ACTIVEINPUT_DIRECT);
    LL_TIM_IC_SetFilter(tim, LL_TIM_CHANNEL_CH1, LL_TIM_IC_FILTER_FDIV32_N8);
    LL_TIM_IC_SetFilter(tim, LL_TIM_CHANNEL_CH2, LL_TIM_IC_FILTER_FDIV32_N8);
    LL_TIM_IC_SetPolarity(tim, LL_TIM_CHANNEL_CH1, LL_TIM_IC_POLARITY_RISING);
    LL_TIM_IC_SetPolarity(tim, LL_TIM_CHANNEL_CH2, LL_TIM_IC_POLARITY_RISING);
    LL_TIM_SetClockSource(tim, LL_TIM_CLK_ENCODER_X4_TI12);  /* A/B 양쪽 엣지 → 4체배 */
    LL_TIM_SetCounter(tim, 0);
    LL_TIM_EnableCounter(tim);
}

int32_t hw_pend_count(void)  { return (int32_t)LL_TIM_GetCounter(TIM2); }
int32_t hw_wheel_count(void) { return (int32_t)LL_TIM_GetCounter(TIM5); }

/* ---------------- 모터 (DRV8874, PH/EN 모드) ---------------- */
static void motor_pwm_init(void)
{
    LL_TIM_SetPrescaler(TIM1, 0);
    LL_TIM_SetAutoReload(TIM1, PWM_ARR);
    LL_TIM_EnableARRPreload(TIM1);
    LL_TIM_OC_SetMode(TIM1, LL_TIM_CHANNEL_CH1, LL_TIM_OCMODE_PWM1);
    LL_TIM_OC_EnablePreload(TIM1, LL_TIM_CHANNEL_CH1);
    LL_TIM_OC_SetCompareCH1(TIM1, 0);
    LL_TIM_CC_EnableChannel(TIM1, LL_TIM_CHANNEL_CH1);
    LL_TIM_EnableAllOutputs(TIM1);                           /* TIM1은 고급 타이머라 MOE 필요 */
    LL_TIM_GenerateEvent_UPDATE(TIM1);
    LL_TIM_EnableCounter(TIM1);
}

void hw_motor_enable(bool on)
{
    if (!on) LL_TIM_OC_SetCompareCH1(TIM1, 0);
    if (on) LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_13);
    else    LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_13);
}

void hw_motor_set_voltage(float volts)
{
    volts *= (float)MOTOR_SIGN;
    if (volts >= 0.0f) LL_GPIO_SetOutputPin(GPIOB, LL_GPIO_PIN_12);   /* PH = 1 */
    else             { LL_GPIO_ResetOutputPin(GPIOB, LL_GPIO_PIN_12); volts = -volts; }

    float duty = volts / SUPPLY_VOLTAGE;
    if (duty > 1.0f) duty = 1.0f;
    LL_TIM_OC_SetCompareCH1(TIM1, (uint32_t)(duty * (float)(PWM_ARR + 1U)));
}

bool hw_motor_fault(void)
{
    return LL_GPIO_IsInputPinSet(GPIOB, LL_GPIO_PIN_14) == 0U;
}

/* ---------------- 버튼 / LED ---------------- */
bool hw_key_pressed(void) { return LL_GPIO_IsInputPinSet(GPIOA, LL_GPIO_PIN_0) == 0U; }

void hw_led(bool on)
{
    if (on) LL_GPIO_ResetOutputPin(GPIOE, LL_GPIO_PIN_2);
    else    LL_GPIO_SetOutputPin(GPIOE, LL_GPIO_PIN_2);
}

/* ---------------- 로그 UART (printf) ---------------- */
static void uart_init(void)
{
    LL_RCC_SetUSARTClockSource(LL_RCC_USART1_CLKSOURCE_PCLK2);
    LL_USART_ConfigCharacter(USART1, LL_USART_DATAWIDTH_8_BIT, LL_USART_PARITY_NONE, LL_USART_STOP_BIT_1);
    LL_USART_SetOverSampling(USART1, LL_USART_OVERSAMPLING_16);
    LL_USART_SetBaudRate(USART1, PCLK2_HZ, LL_USART_PRESCALER_DIV1, LL_USART_OVERSAMPLING_16, LOG_BAUDRATE);
    LL_USART_SetTransferDirection(USART1, LL_USART_DIRECTION_TX);
    LL_USART_Enable(USART1);
}

/* newlib 의 printf 가 최종적으로 부르는 함수 */
int _write(int fd, const char *buf, int len);
int _write(int fd, const char *buf, int len)
{
    (void)fd;
    if (usb_cdc_connected()) {
        /* USB: \n → \r\n 으로 바꿔서 한 번에 넣는다 (줄이 중간에 잘리지 않게) */
        static uint8_t tmp[512];
        uint32_t n = 0;
        for (int i = 0; i < len; i++) {
            if (n + 2U > sizeof tmp) { usb_cdc_write(tmp, n); n = 0; }
            if (buf[i] == '\n') tmp[n++] = '\r';
            tmp[n++] = (uint8_t)buf[i];
        }
        usb_cdc_write(tmp, n);
        return len;                                     /* USB 가 열려 있으면 느린 UART 는 건너뜀 */
    }

    for (int i = 0; i < len; i++) {                     /* UART (PA9) */
        if (buf[i] == '\n') {
            while (!LL_USART_IsActiveFlag_TXE_TXFNF(USART1)) { }
            LL_USART_TransmitData8(USART1, '\r');
        }
        while (!LL_USART_IsActiveFlag_TXE_TXFNF(USART1)) { }
        LL_USART_TransmitData8(USART1, (uint8_t)buf[i]);
    }
    return len;
}

/* ---------------- 제어 주기 타이머 (TIM6) ---------------- */
void hw_control_timer_start(void)
{
    LL_TIM_SetPrescaler(TIM6, TIM_CLK_HZ / 1000000UL - 1U);          /* 1 MHz */
    LL_TIM_SetAutoReload(TIM6, (uint32_t)(CTRL_TS * 1e6f + 0.5f) - 1U);
    LL_TIM_GenerateEvent_UPDATE(TIM6);
    LL_TIM_ClearFlag_UPDATE(TIM6);
    LL_TIM_EnableIT_UPDATE(TIM6);
    NVIC_SetPriority(TIM6_IRQn, 2);
    NVIC_EnableIRQ(TIM6_IRQn);
    LL_TIM_EnableCounter(TIM6);
}

void TIM6_IRQHandler(void);
void TIM6_IRQHandler(void)
{
    if (LL_TIM_IsActiveFlag_UPDATE(TIM6)) {
        LL_TIM_ClearFlag_UPDATE(TIM6);
        hw_control_tick();
    }
}

/* ---------------- 전체 초기화 ---------------- */
void hw_init(void)
{
    LL_AHB2_GRP1_EnableClock(LL_AHB2_GRP1_PERIPH_GPIOA | LL_AHB2_GRP1_PERIPH_GPIOB | LL_AHB2_GRP1_PERIPH_GPIOE);
    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM2 | LL_APB1_GRP1_PERIPH_TIM5 | LL_APB1_GRP1_PERIPH_TIM6);
    LL_APB2_GRP1_EnableClock(LL_APB2_GRP1_PERIPH_TIM1 | LL_APB2_GRP1_PERIPH_USART1);

    /* 모터 핀을 먼저 안전한 상태로: 잠자기(nSLEEP=0), PWM 0 */
    gpio_out(GPIOB, LL_GPIO_PIN_13, LL_GPIO_OUTPUT_PUSHPULL, false);  /* nSLEEP */
    gpio_out(GPIOB, LL_GPIO_PIN_12, LL_GPIO_OUTPUT_PUSHPULL, false);  /* PH */
    gpio_in (GPIOB, LL_GPIO_PIN_14, LL_GPIO_PULL_UP);                 /* nFAULT (오픈드레인) */
    gpio_af (GPIOA, LL_GPIO_PIN_8, LL_GPIO_AF_1, LL_GPIO_PULL_DOWN);  /* TIM1_CH1 → EN */
    motor_pwm_init();

    /* 엔코더: 오픈컬렉터 출력이어도 동작하도록 내부 풀업 */
    gpio_af(GPIOA, LL_GPIO_PIN_15, LL_GPIO_AF_1, LL_GPIO_PULL_UP);    /* TIM2_CH1 */
    gpio_af(GPIOB, LL_GPIO_PIN_3,  LL_GPIO_AF_1, LL_GPIO_PULL_UP);    /* TIM2_CH2 */
    gpio_af(GPIOB, LL_GPIO_PIN_4,  LL_GPIO_AF_2, LL_GPIO_PULL_UP);    /* TIM5_CH1 */
    gpio_af(GPIOB, LL_GPIO_PIN_5,  LL_GPIO_AF_2, LL_GPIO_PULL_UP);    /* TIM5_CH2 */
    encoder_init(TIM2, LL_TIM_CLOCKDIVISION_DIV4);
    encoder_init(TIM5, LL_TIM_CLOCKDIVISION_DIV1);

    /* 로그 UART */
    gpio_af(GPIOA, LL_GPIO_PIN_9,  LL_GPIO_AF_7, LL_GPIO_PULL_UP);    /* USART1_TX */
    gpio_af(GPIOA, LL_GPIO_PIN_10, LL_GPIO_AF_7, LL_GPIO_PULL_UP);    /* USART1_RX */
    uart_init();

    /* 버튼, LED */
    gpio_in (GPIOA, LL_GPIO_PIN_0, LL_GPIO_PULL_UP);
    gpio_out(GPIOE, LL_GPIO_PIN_2, LL_GPIO_OUTPUT_OPENDRAIN, true);   /* HIGH = 꺼짐 */
}
