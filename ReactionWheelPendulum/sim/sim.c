/*
 * sim.c — PC에서 control.c 를 검증하는 리액션 휠 진자 시뮬레이터
 *
 *   ./sim           : 아래에서 출발 → 스윙업 → 균형 (디지털 PID), 결과 요약 출력
 *   ./sim csv       : 위 시뮬레이션의 시계열을 CSV 로 출력 (그래프용)
 *   ./sim hit       : 균형 중 손으로 치는 시험 60가지 → 떨어진 뒤 다시 서는지 확인
 *   ./sim off       : 각도 기준이 조금 틀어진 채 시작한 경우 (-0.5 ~ +0.5 도), 60 s 유지 확인
 *       뒤에 sfb 를 붙이면 PID 대신 상태 피드백 (점검용).  예: ./sim hit sfb
 *   ./sim lqr       : 아래 PLANT 값으로 이산 LQR 이득 K 계산 (config.h 에 넣을 값)
 *
 * 컴파일 (ReactionWheelPendulum 폴더에서):
 *   gcc -O2 -o sim/build/sim sim/sim.c App/control.c -lm
 * 게인을 파일 수정 없이 바꿔 보기:  gcc ... -DPID_D=30.0f -DPID_KW=0.0f ...
 *
 * 펌웨어와 "완전히 같은" control.c 를 쓰고, 엔코더 양자화도 흉내낸다.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "../App/config.h"
#include "../App/control.h"

/* ---------------- 플랜트 (실측 식별값, 2026-11-27) ----------------
 * 흔들기 실험: 주기 0.667 s → w0 = 9.43 rad/s, 쿨롱 마찰 ≈ 0.45% mgl
 * 전압 펄스 실험 (tools/identify.py): J, k, R, 휠 마찰 */
#ifndef MGL
#define MGL   0.4385    /* m*g*l [N m] */
#endif
#ifndef JP
#define JP   0.00493   /* 진자 피벗 기준 관성 (휠 자전 관성 제외) [kg m^2] */
#endif
#ifndef JW
#define JW   3.75e-5   /* 휠(Ø60x10 AL6061) + 모터 회전자 [kg m^2] */
#endif
#ifndef KT
#define KT   0.0468    /* 토크 상수 [N m/A] */
#endif
#ifndef KE
#define KE   0.0468    /* 역기전력 상수 [V s/rad] */
#endif
#ifndef RM
#define RM   11.24     /* 권선 저항 [ohm] */
#endif
#define BP    0.00005   /* 진자 점성 마찰 [N m s] */
#ifndef CP
#define CP    0.00195   /* 진자 쿨롱 마찰 [N m] */
#endif
#define BW    0.000005  /* 휠 점성 마찰 [N m s] */
#ifndef CW
#define CW    0.0024    /* 휠 쿨롱 마찰 [N m] */
#endif

typedef struct { double th, thd, phi, w; } plant_t;  /* phi, w: 휠 상대 각도/속도 */

static void deriv(const plant_t *x, double v, plant_t *dx)
{
    /* 휠에 걸리는 알짜 토크 = 모터 토크 - 휠 축 마찰. 진자는 정확히 그 반작용을 받는다 (발표자료의 식과 같음) */
    double tau  = KT * (v - KE * x->w) / RM - BW * x->w - CW * tanh(x->w / 0.5);
    double thdd = (MGL * sin(x->th) - BP * x->thd - CP * tanh(x->thd / 0.02) - tau) / JP;
    dx->th  = x->thd;
    dx->thd = thdd;
    dx->phi = x->w;
    dx->w   = tau / JW - thdd;
}

static void rk4(plant_t *x, double v, double h)
{
    plant_t k1, k2, k3, k4, t;
#define AX(o, a, k, s) o.th = a->th + s * k.th; o.thd = a->thd + s * k.thd; o.phi = a->phi + s * k.phi; o.w = a->w + s * k.w
    deriv(x, v, &k1);
    AX(t, x, k1, h / 2); deriv(&t, v, &k2);
    AX(t, x, k2, h / 2); deriv(&t, v, &k3);
    AX(t, x, k3, h);     deriv(&t, v, &k4);
    x->th  += h / 6 * (k1.th  + 2 * k2.th  + 2 * k3.th  + k4.th);
    x->thd += h / 6 * (k1.thd + 2 * k2.thd + 2 * k3.thd + k4.thd);
    x->phi += h / 6 * (k1.phi + 2 * k2.phi + 2 * k3.phi + k4.phi);
    x->w   += h / 6 * (k1.w   + 2 * k2.w   + 2 * k3.w   + k4.w);
}

/* 실제 각도 → 엔코더 카운트 (부호/양자화 포함). 시작 시 th = pi 가 카운트 0 */
static int32_t pend_counts(double th)  { return (int32_t)floor((th - M_PI) / (2 * M_PI) * PEND_ENC_CPR) * PEND_ENC_SIGN; }
static int32_t wheel_counts(double ph) { return (int32_t)floor(ph / (2 * M_PI) * WHEEL_ENC_CPR) * WHEEL_ENC_SIGN; }

/* ---------------- 이산 LQR (3x3, 단일 입력) ---------------- */
typedef double m3[3][3];

static void lqr(void)
{
    double c = KT / RM, d = KT * KE / RM;
    /* 선형 모델 x = [th, thd, w], 입력 V */
    m3 A = {{0, 1, 0},
            {MGL / JP, -BP / JP, d / JP},
            {-MGL / JP, BP / JP, -(d + BW) / JW - d / JP}};
    double B[3] = {0, -c / JP, c / JW + c / JP};

    /* ZOH 이산화: Ad = e^{A Ts}, Bd = int e^{A s} ds B  (테일러 급수) */
    double Ts = CTRL_TS;
    m3 Ad = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, term = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}, S = {{0}};
    for (int i = 0; i < 3; i++) S[i][i] = Ts;
    m3 termS; memcpy(termS, S, sizeof S);
    for (int n = 1; n < 20; n++) {
        m3 t = {{0}}, tS = {{0}};
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) {
            t[i][j]  += term[i][k]  * A[k][j] * Ts / n;
            tS[i][j] += termS[i][k] * A[k][j] * Ts / (n + 1);
        }
        memcpy(term, t, sizeof t); memcpy(termS, tS, sizeof tS);
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) { Ad[i][j] += term[i][j]; S[i][j] += termS[i][j]; }
    }
    double Bd[3] = {0};
    for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) Bd[i] += S[i][k] * B[k];

    /* 가중치: 각도를 가장 중요하게, 휠 속도는 천천히 0으로 */
    double Q[3] = {200.0, 1.0, 0.002}, R = 1.0;
    m3 P = {{Q[0], 0, 0}, {0, Q[1], 0}, {0, 0, Q[2]}};
    double K[3] = {0};
    for (int it = 0; it < 200000; it++) {
        double PB[3] = {0}, PA[3][3] = {{0}};
        for (int i = 0; i < 3; i++) for (int k = 0; k < 3; k++) PB[i] += P[i][k] * Bd[k];
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) for (int k = 0; k < 3; k++) PA[i][j] += P[i][k] * Ad[k][j];
        double BPB = 0; for (int i = 0; i < 3; i++) BPB += Bd[i] * PB[i];
        for (int j = 0; j < 3; j++) { K[j] = 0; for (int i = 0; i < 3; i++) K[j] += Bd[i] * PA[i][j]; K[j] /= (R + BPB); }
        m3 Pn;
        for (int i = 0; i < 3; i++) for (int j = 0; j < 3; j++) {
            double v = (i == j) ? Q[i] : 0;
            for (int k = 0; k < 3; k++) v += Ad[k][i] * PA[k][j];
            /* A'PA - A'PB K */
            double APB = 0; for (int k = 0; k < 3; k++) APB += Ad[k][i] * PB[k];
            v -= APB * K[j];
            Pn[i][j] = v;
        }
        memcpy(P, Pn, sizeof P);
    }
    printf("Ts = %g s,  Q = diag(%g, %g, %g),  R = %g\n", Ts, Q[0], Q[1], Q[2], R);
    printf("#define K_THETA                 (%.4ff)\n", K[0]);
    printf("#define K_THETADOT              (%.4ff)\n", K[1]);
    printf("#define K_WHEEL                 (%.5ff)\n", K[2]);
}

/* ---------------- 스윙업 + 균형 시뮬레이션 ---------------- */
static const char *mode_name(ctrl_mode_t m)
{
    static const char *n[] = {"IDLE", "SWINGUP", "BALANCE", "FAULT"};
    return n[m];
}

static ctrl_law_t law = LAW_PID;

static int run(int csv)
{
    plant_t x = { .th = M_PI + 0.001, .thd = 0, .phi = 0, .w = 0 };
    const double h = 1e-4;                      /* 플랜트 적분 간격 */
    const int sub = (int)(CTRL_TS / h + 0.5);
    const double T_END = 20.0;

    ctrl_init(pend_counts(x.th), wheel_counts(x.phi));
    ctrl_select_law(law);
    ctrl_set_enabled(true);

    double t_balance = -1, max_w = 0, max_u = 0, max_th_after = 0;
    ctrl_mode_t last = CTRL_IDLE;
    int switches = 0;
    if (csv) printf("t,mode,theta,theta_dot,wheel_speed,u\n");

    for (int k = 0; k * CTRL_TS < T_END; k++) {
        double t = k * CTRL_TS;
        float u = ctrl_step(pend_counts(x.th), wheel_counts(x.phi));
        ctrl_status_t st = ctrl_get_status();
        double v = (double)MOTOR_SIGN * u;      /* 펌웨어의 모터 출력부와 같은 부호 처리 */
        for (int i = 0; i < sub; i++) rk4(&x, v, h);

        if (st.mode != last) {
            switches++;
            if (!csv) printf("  t=%6.3f s  %-8s -> %s\n", t, mode_name(last), mode_name(st.mode));
            if (st.mode == CTRL_BALANCE && t_balance < 0) t_balance = t;
            last = st.mode;
        }
        if (fabs(x.w) > max_w) max_w = fabs(x.w);
        if (fabs(u) > max_u) max_u = fabs(u);
        if (t_balance >= 0 && t > t_balance + 3.0) {
            double th = fabs(remainder(x.th, 2 * M_PI));
            if (th > max_th_after) max_th_after = th;
        }
        if (csv && k % 5 == 0)
            printf("%.3f,%d,%.4f,%.3f,%.2f,%.3f\n", t, st.mode, st.theta, st.theta_dot, st.wheel_speed, st.u);
    }

    if (csv) return 0;
    double th_end = remainder(x.th, 2 * M_PI);
    printf("\n결과 (%.0f s):\n", T_END);
    printf("  균형 진입 시각       : %s%.2f s\n", t_balance < 0 ? "실패 " : "", t_balance);
    printf("  최종 각도            : %.2f deg (모드 %s)\n", th_end * 180 / M_PI, mode_name(last));
    printf("  균형 3초 후 최대 각도 : %.2f deg\n", max_th_after * 180 / M_PI);
    printf("  최대 휠 속도         : %.1f rad/s (한계 %.0f)\n", max_w, (double)WHEEL_SPEED_LIMIT);
    printf("  최대 전압            : %.2f V\n", max_u);
    int ok = t_balance >= 0 && last == CTRL_BALANCE && max_th_after < 5 * M_PI / 180;
    printf("  판정                 : %s\n", ok ? "PASS" : "FAIL");
    return ok ? 0 : 1;
}

/* 60 s 시뮬레이션 1회. 서 있으면 1.
 *   hit    : t = 12 s 에 진자 각속도를 이만큼 바꿈 [rad/s] (손으로 치기)
 *   hold   : 떨어진 뒤 아래에서 손으로 1 s 잡아 세웠다가 놓기
 *   offset : 시작할 때 각도 기준이 틀어진 정도 [deg] */
static int trial(double hit, int hold, double offset)
{
    plant_t x = { .th = M_PI + 0.001 };
    int32_t off = (int32_t)lround(offset / 360.0 * PEND_ENC_CPR);
    double  t_up = -1, max_w = 0, t_hold = 0;
    int     hit_done = 0, held = 0, falls = 0;
    ctrl_mode_t last = CTRL_IDLE;

    ctrl_init(pend_counts(x.th) + off, wheel_counts(x.phi));
    ctrl_select_law(law);
    ctrl_set_enabled(true);

    for (int k = 0; k * CTRL_TS < 60.0; k++) {
        double t = k * CTRL_TS;
        double bottom = M_PI + 2 * M_PI * round((x.th - M_PI) / (2 * M_PI));
        if (!hit_done && t >= 12.0) { x.thd += hit; hit_done = 1; }
        if (hold && held == 0 && t > 12.3 && fabs(x.th - bottom) < 0.05) { held = 1; t_hold = t; }
        if (held == 1) {
            x.th = bottom; x.thd = 0;
            if (t > t_hold + 1.0) held = 2;
        }
        float u = ctrl_step(pend_counts(x.th), wheel_counts(x.phi));
        ctrl_mode_t m = ctrl_get_status().mode;
        for (int i = 0; i < (int)(CTRL_TS / 1e-4 + 0.5); i++) rk4(&x, (double)MOTOR_SIGN * u, 1e-4);
        if (m != last) {
            if (last == CTRL_BALANCE) falls++;
            if (m == CTRL_BALANCE) t_up = t;
            last = m;
        }
        if (last == CTRL_BALANCE && t > t_up + 1.0 && fabs(x.w) > max_w) max_w = fabs(x.w);
    }
    int ok = last == CTRL_BALANCE && 60.0 - t_up > 3.0;
    printf("  치기 %+5.1f rad/s  %s  기준 오차 %+.1f 도 : %-4s 놓침 %d회, 마지막으로 선 시각 %5.1f s, 균형 중 최대 휠 %3.0f rad/s%s\n",
           hit, hold ? "아래에서 잡음" : "그냥 둠      ", offset, ok ? "OK" : "FAIL", falls, t_up, max_w,
           last == CTRL_FAULT ? " (FAULT)" : "");
    return ok;
}

static int hit_test(void)
{
    static const double h[] = {0.5, 1, 1.5, 2, 3, 4, 6, 8, 10, 14, 18, 22};
    int ok = 0, n = 0;
    for (int hold = 0; hold < 2; hold++)
        for (int i = 0; i < 12; i++)
            for (int s = -1; s < 2; s += 2) { n++; ok += trial(s * h[i], hold, 0); }
    for (int i = 0; i < 12; i++) { n++; ok += trial(h[i], 0, -0.2); }
    printf("판정: %d / %d %s\n", ok, n, ok == n ? "PASS" : "FAIL");
    return ok == n ? 0 : 1;
}

static int offset_test(void)
{
    static const double o[] = {0, -0.1, 0.1, -0.2, 0.2, -0.5, 0.5};
    int ok = 0;
    for (int i = 0; i < 7; i++) ok += trial(0, 0, o[i]);
    printf("판정: %d / 7 %s\n", ok, ok == 7 ? "PASS" : "FAIL");
    return ok == 7 ? 0 : 1;
}

int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "lqr") == 0) { lqr(); return 0; }
    if (strcmp(argv[argc - 1], "sfb") == 0) { law = LAW_STATE_FB; argc--; }
    if (argc > 1 && strcmp(argv[1], "hit") == 0) return hit_test();
    if (argc > 1 && strcmp(argv[1], "off") == 0) return offset_test();
    return run(argc > 1 && strcmp(argv[1], "csv") == 0);
}
