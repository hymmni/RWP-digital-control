/*
 * hw.h — 보드 하드웨어 (STM32C552CET6, LL 드라이버)
 *
 *  기능                     핀      주변장치
 *  ----------------------  ------  -------------------------------
 *  진자 엔코더 A / B        PA15 / PB3   TIM2 CH1/CH2 (32bit, 4체배)
 *  휠 모터 엔코더 A / B     PB4  / PB5   TIM5 CH1/CH2 (32bit, 4체배)
 *  DRV8874 EN  (PWM)        PA8          TIM1 CH1, 20 kHz
 *  DRV8874 PH  (방향)       PB12         GPIO 출력
 *  DRV8874 nSLEEP           PB13         GPIO 출력 (HIGH = 동작)
 *  DRV8874 nFAULT           PB14         GPIO 입력, 풀업 (LOW = 고장)
 *  로그 UART TX / RX        PA9  / PA10  USART1, 115200 8N1
 *  사용자 버튼 KEY          PA0          (보드 내장, 누르면 LOW)
 *  LED                      PE2          (보드 내장, LOW = 켜짐)
 *  제어 주기 타이머         -            TIM6 인터럽트, CTRL_TS 마다
 *
 *  엔코더 핀은 모두 5V 입력 허용(FT) 핀이다.
 */
#ifndef HW_H
#define HW_H

#include <stdbool.h>
#include <stdint.h>

void    hw_init(void);              /* 위 모든 주변장치 초기화 (모터는 꺼진 상태) */

int32_t hw_pend_count(void);        /* 진자 엔코더 누적 카운트 */
int32_t hw_wheel_count(void);       /* 휠 엔코더 누적 카운트 */

void    hw_motor_enable(bool on);   /* DRV8874 nSLEEP. false = 출력 끊김(자유 회전) */
void    hw_motor_set_voltage(float volts);  /* +/- 전압 → PWM 듀티 + 방향 */
bool    hw_motor_fault(void);       /* DRV8874 nFAULT 가 LOW 이면 true */

bool    hw_key_pressed(void);
void    hw_led(bool on);

void    hw_control_timer_start(void);       /* 이후 CTRL_TS 마다 hw_control_tick() 호출 */
extern void hw_control_tick(void);          /* main.c 에서 구현 (인터럽트 안에서 실행됨) */

#endif /* HW_H */
