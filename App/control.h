/*
 * control.h — 리액션 휠 진자 제어기 (하드웨어와 무관한 순수 C)
 *
 * 엔코더 카운트를 받아서 모터 전압을 돌려준다.
 * HAL/레지스터를 전혀 쓰지 않으므로 PC 시뮬레이션(sim/)에서도 그대로 돌아간다.
 */
#ifndef CONTROL_H
#define CONTROL_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    FAULT_NONE = 0,
    FAULT_WHEEL_OVERSPEED,  /* 휠 과속 */
    FAULT_RETRY,            /* 연속으로 너무 많이 놓침 */
    FAULT_LOST_REF,         /* 아래가 아닌 각도에서 멈춰 있음 (각도 기준이 틀어짐 / 손으로 잡음) */
} ctrl_fault_t;

typedef enum {
    LAW_PID = 0,            /* 디지털 PID + 휠 속도 피드백 (기본) */
    LAW_STATE_FB,           /* 상태 피드백 (장치 점검용) */
} ctrl_law_t;

typedef enum {
    CTRL_IDLE = 0,   /* 모터 정지, 대기 */
    CTRL_SWINGUP,    /* 에너지 기반 스윙업 */
    CTRL_BALANCE,    /* 위에서 균형 유지 (상태 피드백) */
    CTRL_FAULT       /* 안전 정지. ctrl_set_enabled(false) 후 다시 켜야 풀림 */
} ctrl_mode_t;

typedef struct {
    ctrl_mode_t mode;
    float theta;        /* 진자 각도 [rad], 0 = 똑바로 섬, ±pi = 늘어짐 */
    float theta_dot;    /* 진자 각속도 [rad/s] */
    float wheel_speed;  /* 휠 각속도 (진자 기준 상대 속도) [rad/s] */
    float energy;       /* 정규화 에너지: 0 = 위에서 정지, -2 = 아래에서 정지 */
    float u;            /* 이번 주기 모터 전압 명령 [V] */
    ctrl_fault_t fault; /* FAULT 원인 */
    ctrl_law_t law;     /* 균형 제어기 종류 */
} ctrl_status_t;

/* 전원 켤 때 한 번. 이때 진자는 아래로 가만히 늘어져 있어야 한다. */
void ctrl_init(int32_t pend_count, int32_t wheel_count);

/* 지금 위치를 "아래로 늘어진 상태(theta = pi)" 로 다시 잡는다. 대기 상태에서만. */
void ctrl_rezero(int32_t pend_count);

/* 시작/정지 (버튼). 켜면 각도에 따라 SWINGUP 또는 BALANCE 로 들어간다. */
void ctrl_set_enabled(bool enabled);

/* 균형 제어기 고르기. 대기 상태에서만 바뀐다. */
void ctrl_select_law(ctrl_law_t law);

/* CTRL_TS 마다 한 번 호출. 반환값 = 모터 전압 명령 [V] (+/- MOTOR_VMAX 로 제한됨) */
float ctrl_step(int32_t pend_count, int32_t wheel_count);

/* 현재 상태 복사본 (로그용) */
ctrl_status_t ctrl_get_status(void);

#endif /* CONTROL_H */
