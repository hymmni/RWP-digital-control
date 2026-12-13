/*
 * config.h — 리액션 휠 진자 설정값 모음
 *
 * 하드웨어 사양, 부호(방향), 제어 이득은 모두 이 파일에서만 바꾸면 된다.
 * 단위: 각도 [rad], 각속도 [rad/s], 전압 [V], 시간 [s]
 *
 * 각도 기준: theta = 0 이 "똑바로 선" 상태, 반시계(+), 늘어진 상태는 theta = ±pi
 * 전원을 켤 때 진자가 아래로 가만히 늘어져 있어야 한다 (그 위치를 theta = pi 로 잡음).
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ===================== 제어 주기 ===================== */
#define CTRL_TS                 0.001f      /* 제어 주기 [s] → 1 kHz. MATLAB 이산화 Ts와 같아야 함 */

/* ===================== 엔코더 ===================== */
/* 진자 축: Autonics E50S8-2048 (2048 P/R) × 4체배 */
#define PEND_ENC_CPR            8192
/* 휠 모터: MB-3866E 엔코더 200 P/R × 4체배 (확인: 한 바퀴 약 800 카운트) */
#define WHEEL_ENC_CPR           800
/* 부호 규칙: "정면에서 볼 때 반시계 방향 = +" 로 두 엔코더를 통일한다.
 * 확인(2026-11-27): 진자 반시계 → +,  휠 반시계 → - (엔코더가 반대 방향으로 장착됨) → 휠 -1 */
#define PEND_ENC_SIGN           (+1)
#define WHEEL_ENC_SIGN          (-1)

/* ===================== 모터 / DRV8874 ===================== */
#define SUPPLY_VOLTAGE          24.0f       /* 모터 전원 전압 [V] */
#define MOTOR_VMAX              24.0f       /* 최대 토크가 약 0.10 N·m 뿐이라 균형에는 전압을 다 써야 함 */
#define MOTOR_SIGN              (+1)        /* 확인(2026-11-27): +전압 → 휠 반시계(+) */
#define PWM_FREQ_HZ             20000U      /* DRV8874 EN 핀 PWM 주파수 (가청 대역 밖) */

/* ===================== 속도 추정 필터 ===================== */
/* 엔코더 차분으로 속도를 구한 뒤 1차 저역통과 필터. 차단 주파수 [Hz] */
#define PEND_VEL_LPF_HZ         50.0f
#define WHEEL_VEL_LPF_HZ        20.0f       /* 휠 엔코더 분해능이 낮아서 더 강하게 거름 */

/* ===================== 스윙업 (에너지 기반) ===================== */
/* 진자 자연 진동수 w0 = sqrt(m*g*l / J) [rad/s]
 * 측정법: 진자를 아래에서 작게 흔들어 10번 왕복 시간 T10 을 재면 w0 = 2*pi*10 / T10  */
#define PEND_OMEGA0             9.43f       /* 측정(2026-11-27): 주기 0.667 s */
#define SWING_GAIN              6.0f        /* [V / (정규화 에너지 * rad/s)] */
#define SWING_VMAX              12.0f       /* 스윙업 최대 전압 [V]. 낮출수록 여러 번 흔들며 천천히 올라옴 */
/* 목표 정규화 에너지. 0 = 꼭대기에서 정지. 살짝 + 로 해야 마찰을 이기고 넘어온다.
 * 알맞은 값은 마찰에 따라 달라지므로 SWING_E_TARGET 에서 시작해 한 번 흔들 때마다 자동 보정한다:
 *   꼭대기에 못 미침 → +STEP,   잡기엔 너무 빨리 지나감 → -STEP */
#ifndef SWING_E_TARGET
#define SWING_E_TARGET          0.1f        /* 0.05 로 낮추면 천천히 올라와서 잡기까지 약 2초 더 걸림 */
#endif
#ifndef SWING_E_STEP
#define SWING_E_STEP            0.01f
#endif
#define SWING_E_MIN             0.0f
#define SWING_E_MAX             0.15f
#define SWING_KICK_V            4.0f        /* 정지 상태에서 처음 한 번 밀어주는 전압 [V] */
#define SWING_KICK_TIME         0.15f       /* 그 시간 [s] */

/* ===================== 균형: 디지털 PID (기본 제어기) ===================== */
/* Simulink 의 PID(z) 블록과 같은 식: 병렬형, Forward Euler, 주기 CTRL_TS
 *   d[k]   = N * (D*phi[k] - f[k])                       미분 (필터 포함)
 *   u[k]   = P*phi[k] + i[k] + d[k] + KW*휠속도[k]        전압 [V]
 *   i[k+1] = i[k] + I*Ts*phi[k]    (+-PID_I_LIMIT 로 제한 = anti-windup)
 *   f[k+1] = f[k] + Ts*d[k]
 * phi = 똑바로 선 위치 기준 각도 (이 코드의 theta).  P, I, D, N 은 발표자료 25쪽 값 그대로.
 * PID_KW = 0, PID_I_LIMIT = 24 로 바꾸면 발표자료의 PID 그대로가 된다. */
#ifndef PID_P
#define PID_P                   340.0f
#endif
#ifndef PID_I
#define PID_I                   880.0f
#endif
#ifndef PID_D
#define PID_D                   20.0f       /* 휠이 너무 빨라지면 30 까지 올려 볼 것 (감쇠 증가) */
#endif
#define PID_N                   100.0f      /* 미분 필터. N*CTRL_TS < 2 여야 필터가 안정 (Forward Euler) */
#ifndef PID_KW
#define PID_KW                  0.1f        /* 휠 속도 피드백 (P제어) [V/(rad/s)]: 휠이 계속 빨라지는 것을 막음 */
#endif
#ifndef PID_I_LIMIT
#define PID_I_LIMIT             1.0f        /* 적분 항 제한 [V] (anti-windup) */
#endif

/* ===================== 균형: 상태 피드백 (장치 점검용, p 키로 전환) ===================== */
/* u = -(K_THETA*theta + K_THETADOT*theta_dot + K_WHEEL*wheel_speed)   [V]
 * MATLAB:  K = dlqr(Ad, Bd, Q, R)  또는  place(...)  결과를 그대로 넣으면 된다.
 * 아래 값: 실측 식별 모델 (sim/sim.c 참고) + Q = diag(200, 1, 0.002), R = 1, Ts = 1 ms 의 이산 LQR.
 *   식별값 (2026-11-27): J = 0.00493 kg·m², mgl = 0.4385 N·m, Jw = 3.75e-5 kg·m²,
 *                         k = 0.0468 N·m/A, R = 11.24 Ω   (tools/identify.py) */
#define K_THETA                 (-366.82f)
#define K_THETADOT              (-38.92f)
#define K_WHEEL                 (-0.1087f)

#define CATCH_ANGLE_DEG         10.0f       /* |theta| 가 이 안으로 들어오면 균형 제어로 전환. 24V 정지 유지 한계 약 13° */
#ifndef CATCH_ENERGY
#define CATCH_ENERGY            0.03f       /* 스윙업→균형 전환 시 |정규화 에너지| 가 이보다 작아야 함 (너무 빠르게 지나가면 안 잡음).
                                               11월 30일 실측: -0.007 에서 성공, 0.085 에서는 모터 힘이 모자라 놓침 */
#endif
#define FALL_ANGLE_DEG          25.0f       /* |theta| 가 이 밖으로 나가면 다시 스윙업 */

/* ===================== 안전 ===================== */
#define WHEEL_SPEED_LIMIT       480.0f      /* 휠 속도 한계 [rad/s]. 24V 무부하 약 510. 균형 중 넘으면 포기하고 다시 스윙업 */
#define SAT_GIVEUP_TIME         0.5f        /* 균형 중 전압이 최대(95%)에 이 시간 이상 붙어 있으면 균형을 포기하고
                                               진자가 떨어지게 둔 뒤 다시 스윙업 [s] */
#define OVERSPEED_TIME          1.0f        /* 스윙업 중 휠 과속이 이 시간 이상 계속되면 FAULT [s] */

/* ===================== 떨어졌을 때 다시 스윙업 ===================== */
#define BALANCE_OK_TIME         3.0f        /* 이 시간 이상 서 있으면 "성공" 으로 보고 실패 횟수를 0 으로 [s] */
#define MAX_RETRY               10          /* 성공 없이 이만큼 연속으로 놓치면 FAULT */
#define STILL_COUNTS            8           /* 진자 카운트 변화가 이 안이면 "멈춰 있음" (약 0.35도) */
#define REKICK_TIME             0.5f        /* 스윙업 중 아래에 이 시간 멈춰 있으면 다시 밀어줌 [s] */
#define LOST_REF_TIME           3.0f        /* 스윙업 중 아래가 아닌 각도로 이 시간 멈춰 있으면 FAULT [s]
                                               (각도 기준이 틀어졌거나 손으로 잡고 있음) */
#define MUST_FALL_TIME          2.0f        /* 균형을 포기했는데 이 시간 안에 FALL_ANGLE_DEG 밖으로 안 떨어지면 FAULT [s]
                                               (위에 서 있었다면 반드시 떨어짐 → 실제로는 위가 아님 = 각도 기준이 틀어짐) */
#define PEND_GLITCH_COUNTS      40          /* 1 ms 동안 진자 카운트가 이보다 많이 변하면 "튐" 으로 셈
                                               (물리적 최대 약 22 카운트/ms) */

/* ===================== 모터 방향 테스트 (모니터에서 + / - 키) ===================== */
#define TEST_VOLTAGE            3.0f        /* 테스트 전압 [V] */
#define TEST_PULSE_S            0.5f        /* 한 번 누를 때 돌리는 시간 [s] */

/* ===================== 노이즈 테스트 (모니터에서 n 키) ===================== */
/* 진자를 손으로 아래에 꽉 잡은 채로 실행. 모터에 ±NOISE_VOLTAGE 를 0.1 s 마다 번갈아 2 s 동안 걸고
 * 그동안 진자 카운트가 얼마나 변했는지 보고한다. 손으로 잡고 있으니 원래는 거의 안 변해야 함. */
#define NOISE_VOLTAGE           24.0f
#define NOISE_TIME_S            2.0f

/* ===================== 시스템 식별 실험 (모니터에서 i 키) ===================== */
/* 진자가 아래로 가만히 있을 때 휠에 ID_VOLTAGE 를 ID_PULSE_S 동안 걸고 (이후 0 V = 브레이크),
 * ID_TOTAL_S 동안 1 kHz 로 엔코더를 기록해서 PC 로 보낸다. */
#define ID_VOLTAGE              6.0f
#define ID_PULSE_S              0.4f
#define ID_TOTAL_S              1.5f

/* ===================== 로그 ===================== */
#define LOG_PERIOD_MS           20U         /* CSV 로그 주기 [ms] (50 Hz) */
#define LOG_BAUDRATE            115200U

#endif /* CONFIG_H */
