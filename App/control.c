/*
 * control.c — 리액션 휠 진자 제어기
 *
 *   상태 추정:  엔코더 카운트 → 각도, 차분 + 저역통과 필터 → 각속도
 *   스윙업:     에너지 기반. 진자 에너지가 "위에서 정지" 에너지(0)가 되도록 펌핑
 *   균형:       디지털 PID + 휠 속도 피드백 (기본)  또는  상태 피드백 u = -K x (점검용)
 *   떨어지면:    |theta| > FALL_ANGLE_DEG → 자동으로 다시 스윙업
 *   안전:       계속 놓치거나, 각도 기준이 틀어졌거나, 휠 과속이 계속되면 FAULT
 */
#include "control.h"
#include "config.h"
#include <math.h>

#define PI_F        3.14159265358979f
#define TWO_PI_F    6.28318530717959f
#define DEG2RAD(d)  ((d) * (PI_F / 180.0f))

static ctrl_status_t s;
static bool    enabled;
static int32_t prev_pend_count;
static int32_t prev_wheel_count;
static int32_t pend_zero_count;     /* 진자가 늘어진 위치의 카운트 */
static float   a_pend, a_wheel;     /* LPF 계수 */
static float   kick_timer;          /* 스윙업 시작 시 밀어주기 남은 시간 [s] */
static float   sat_timer;           /* 균형 중 전압 포화가 계속된 시간 [s] */
static float   over_timer;          /* 스윙업 중 휠 과속이 계속된 시간 [s] */
static float   balance_timer;       /* 균형을 유지한 시간 [s] */
static float   still_timer;         /* 진자가 멈춰 있는 시간 [s] */
static int32_t still_count;         /* 멈춤 판정 기준 카운트 */
static int     retries;             /* 성공 없이 연속으로 놓친 횟수 */
static bool    must_fall;           /* 균형 포기 후: 진자가 확실히 떨어질 때까지 다시 잡지 않음 */
static float   fall_timer;          /* 균형 포기 후 떨어지기를 기다린 시간 [s] */
static float   e_target;            /* 스윙업 목표 에너지 (자동 보정됨) */
static bool    swing_judged;        /* 이번 흔들림을 이미 평가했는지 */
static float   prev_theta;          /* 직전 주기의 각도 */
static float   pid_i, pid_f;        /* PID 적분 항 [V], 미분 필터 상태 */

static float wrap_pi(float x)
{
    while (x > PI_F)   x -= TWO_PI_F;
    while (x < -PI_F)  x += TWO_PI_F;
    return x;
}

static float clampf(float x, float lim)
{
    if (x > lim)  return lim;
    if (x < -lim) return -lim;
    return x;
}

static float lpf_coeff(float fc_hz)
{
    /* y += a * (x - y),  a = 1 - exp(-2*pi*fc*Ts) */
    return 1.0f - expf(-TWO_PI_F * fc_hz * CTRL_TS);
}

void ctrl_init(int32_t pend_count, int32_t wheel_count)
{
    s = (ctrl_status_t){ .mode = CTRL_IDLE, .theta = PI_F, .energy = -2.0f, .law = LAW_PID };
    enabled          = false;
    pend_zero_count  = pend_count;
    prev_pend_count  = pend_count;
    prev_wheel_count = wheel_count;
    a_pend           = lpf_coeff(PEND_VEL_LPF_HZ);
    a_wheel          = lpf_coeff(WHEEL_VEL_LPF_HZ);
    kick_timer       = 0.0f;
    still_count      = pend_count;
    pid_i            = 0.0f;
    pid_f            = PID_D * PI_F;
    e_target         = SWING_E_TARGET;
    prev_theta       = PI_F;
}

void ctrl_select_law(ctrl_law_t law)
{
    if (s.mode == CTRL_IDLE) s.law = law;
}

void ctrl_rezero(int32_t pend_count)
{
    if (s.mode != CTRL_IDLE) return;
    pend_zero_count = pend_count;
    s.theta = PI_F;
}

static void enter_fault(ctrl_fault_t why)
{
    s.mode  = CTRL_FAULT;
    s.fault = why;
}

static void enter_balance(void)
{
    s.mode        = CTRL_BALANCE;
    sat_timer     = 0.0f;
    balance_timer = 0.0f;
    pid_i         = 0.0f;
}

static void enter_swingup(float kick_time)
{
    s.mode      = CTRL_SWINGUP;
    kick_timer  = kick_time;
    over_timer  = 0.0f;
    still_timer = 0.0f;
}

/* 균형을 놓쳤을 때: 다시 스윙업. 계속 실패하면 FAULT */
static void lost_balance(bool still_near_top)
{
    if (++retries > MAX_RETRY) {
        enter_fault(FAULT_RETRY);
        return;
    }
    enter_swingup(0.0f);                /* 이미 움직이는 중이므로 밀어주기 없음 */
    must_fall  = still_near_top;
    fall_timer = 0.0f;
}

static void enter_running_mode(void)
{
    s.fault   = FAULT_NONE;
    retries   = 0;
    must_fall = false;
    if (fabsf(s.theta) < DEG2RAD(CATCH_ANGLE_DEG)) enter_balance();
    else                                           enter_swingup(SWING_KICK_TIME);
}

void ctrl_set_enabled(bool en)
{
    enabled = en;
    if (en) {
        enter_running_mode();
    } else {
        s.mode = CTRL_IDLE;
    }
}

/* ---------------- 상태 추정 ---------------- */
static void update_state(int32_t pend_count, int32_t wheel_count)
{
    /* int32 차분은 카운터가 한 바퀴 넘어가도(overflow) 올바르게 계산된다 */
    int32_t d_pend  = pend_count - prev_pend_count;
    int32_t d_wheel = wheel_count - prev_wheel_count;
    prev_pend_count  = pend_count;
    prev_wheel_count = wheel_count;

    const float pend_rad_per_cnt  = PEND_ENC_SIGN  * TWO_PI_F / (float)PEND_ENC_CPR;
    const float wheel_rad_per_cnt = WHEEL_ENC_SIGN * TWO_PI_F / (float)WHEEL_ENC_CPR;

    /* 늘어진 위치 = pi  →  theta = wrap(pi + 늘어진 위치로부터의 각도) */
    float from_bottom = (float)(pend_count - pend_zero_count) * pend_rad_per_cnt;
    s.theta = wrap_pi(PI_F + from_bottom);

    float raw_theta_dot = (float)d_pend  * pend_rad_per_cnt  / CTRL_TS;
    float raw_wheel     = (float)d_wheel * wheel_rad_per_cnt / CTRL_TS;
    s.theta_dot   += a_pend  * (raw_theta_dot - s.theta_dot);
    s.wheel_speed += a_wheel * (raw_wheel     - s.wheel_speed);

    /* 진자가 멈춰 있는 시간 */
    int32_t moved = pend_count - still_count;
    if (moved > STILL_COUNTS || moved < -STILL_COUNTS) {
        still_count = pend_count;
        still_timer = 0.0f;
    } else {
        still_timer += CTRL_TS;
    }

    /* 정규화 에너지 E / (m g l) = 0.5 (theta_dot / w0)^2 + (cos(theta) - 1) */
    float r = s.theta_dot / PEND_OMEGA0;
    s.energy = 0.5f * r * r + (cosf(s.theta) - 1.0f);
}

/* ---------------- 제어 법칙 ---------------- */
static float swingup_law(void)
{
    if (kick_timer > 0.0f) {            /* 완전히 멈춰 있으면 에너지 법칙이 0을 내므로 한 번 밀어줌 */
        kick_timer -= CTRL_TS;
        return SWING_KICK_V;
    }
    /* 모터 토크의 반작용이 진자에 걸린다 (진자 토크 = -모터 토크).
     * 진자 토크를 (E_target - E) * theta_dot 방향으로 주면 에너지가 E_target 으로 간다.
     * → 모터 전압 = SWING_GAIN * (E - E_target) * theta_dot
     * E_target 을 0(꼭대기 정지)보다 살짝 크게 잡아야 마찰을 이기고 균형 범위로 들어온다. */
    float u = SWING_GAIN * (s.energy - e_target) * s.theta_dot;
    return clampf(u, SWING_VMAX);
}

/* 디지털 PID (식은 config.h 참고). 미분 필터는 항상 돌려서 균형으로 넘어가는 순간 튀지 않게 하고,
 * 적분은 균형 중에만 한다. */
static float pid_law(void)
{
    float d = PID_N * (PID_D * s.theta - pid_f);
    float u = PID_P * s.theta + pid_i + d + PID_KW * s.wheel_speed;

    pid_f += CTRL_TS * d;
    if (s.mode == CTRL_BALANCE) pid_i = clampf(pid_i + PID_I * CTRL_TS * s.theta, PID_I_LIMIT);
    else                        pid_i = 0.0f;
    return u;
}

static float state_fb_law(void)
{
    return -(K_THETA * s.theta + K_THETADOT * s.theta_dot + K_WHEEL * s.wheel_speed);
}

/* 스윙업 목표 에너지 자동 보정. 위쪽 절반을 지날 때마다 한 번만 평가한다. */
static void tune_swing_target(void)
{
    if (fabsf(s.theta) > 0.5f * PI_F) {                     /* 아래쪽 절반: 다음 평가 준비 */
        swing_judged = false;
    } else if (!swing_judged) {
        bool crossed_top = (s.theta > 0.0f) != (prev_theta > 0.0f);
        bool turned_back = s.theta * s.theta_dot > 0.0f     /* 꼭대기에서 멀어지는 중인데 아직 안 넘음 */
                           && s.theta * prev_theta > 0.0f;
        if (crossed_top) {
            /* 세게 맞아서 에너지가 아주 클 때는 에너지 법칙이 줄이는 중이므로 건드리지 않는다 */
            if (s.energy > CATCH_ENERGY && s.energy < e_target + 0.1f) e_target -= SWING_E_STEP;
            swing_judged = true;
        } else if (turned_back) {
            if (fabsf(s.theta) < DEG2RAD(40.0f)) e_target += SWING_E_STEP;
            swing_judged = true;
        }
        if (e_target > SWING_E_MAX) e_target = SWING_E_MAX;
        if (e_target < SWING_E_MIN) e_target = SWING_E_MIN;
    }
}

/* ---------------- 모드 전환 ---------------- */
static void update_mode(void)
{
    float abs_th = fabsf(s.theta);
    bool  overspeed = fabsf(s.wheel_speed) > WHEEL_SPEED_LIMIT;

    if (s.mode == CTRL_SWINGUP) {
        /* 균형 포기 후에는 진자가 확실히 떨어진 것을 보고 나서야 다시 잡는다 */
        if (abs_th > DEG2RAD(FALL_ANGLE_DEG)) must_fall = false;
        if (must_fall) {
            fall_timer += CTRL_TS;
            if (fall_timer > MUST_FALL_TIME) {              /* 안 떨어짐 = 실제로는 위가 아님 */
                enter_fault(FAULT_LOST_REF);
                return;
            }
        }

        /* 각도만 보면 너무 빠르게 지나가는 순간에도 잡으려 해서 실패한다 → 에너지도 확인 */
        if (!must_fall && !overspeed && abs_th < DEG2RAD(CATCH_ANGLE_DEG) && fabsf(s.energy) < CATCH_ENERGY) {
            enter_balance();
            return;
        }
        /* 아래에 멈춰 버리면 에너지 법칙이 0 V 를 내므로 다시 밀어준다 */
        if (s.energy < -1.9f) {
            if (still_timer > REKICK_TIME) enter_swingup(SWING_KICK_TIME);
        } else if (still_timer > LOST_REF_TIME) {
            enter_fault(FAULT_LOST_REF);
            return;
        }
        over_timer = overspeed ? over_timer + CTRL_TS : 0.0f;
        if (over_timer > OVERSPEED_TIME) enter_fault(FAULT_WHEEL_OVERSPEED);

    } else if (s.mode == CTRL_BALANCE) {
        if (abs_th > DEG2RAD(FALL_ANGLE_DEG)) {
            lost_balance(false);                            /* 떨어짐 */
        } else if (overspeed || sat_timer > SAT_GIVEUP_TIME) {
            lost_balance(true);                             /* 모터 힘이 모자람 → 포기하고 떨어뜨림 */
        } else {
            balance_timer += CTRL_TS;
            if (balance_timer > BALANCE_OK_TIME) retries = 0;
        }
    }
}

float ctrl_step(int32_t pend_count, int32_t wheel_count)
{
    update_state(pend_count, wheel_count);
    update_mode();
    if (s.mode == CTRL_SWINGUP) tune_swing_target();
    prev_theta = s.theta;

    float u_pid = pid_law();            /* 미분 필터를 이어 가기 위해 매 주기 계산 */
    float u;
    switch (s.mode) {
    case CTRL_SWINGUP: u = swingup_law(); break;
    case CTRL_BALANCE: u = (s.law == LAW_PID) ? u_pid : state_fb_law(); break;
    default:           u = 0.0f;          break;
    }
    s.u = clampf(u, MOTOR_VMAX);

    if (s.mode == CTRL_BALANCE && fabsf(s.u) >= 0.95f * MOTOR_VMAX) sat_timer += CTRL_TS;
    else                                                            sat_timer  = 0.0f;
    return s.u;
}

ctrl_status_t ctrl_get_status(void)
{
    return s;
}
