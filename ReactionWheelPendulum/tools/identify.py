#!/usr/bin/env python3
"""식별 실험 데이터(id_*.csv)에서 진자/모터 파라미터 추정 (Python 기본 모듈만 사용)

    python3 tools/identify.py id_*.csv

모델 (theta: 아래 기준 진자각, w: 휠 상대 속도, 둘 다 반시계 +)
    J  th''          = -mgl sin(th) - tau
    Jw (th'' + w')   =  tau - c sign(w)          (c: 휠 쿨롱 마찰)
    tau = (k/R) (V - k w)
알고 있는 값: w0^2 = mgl/J (흔들기 실험),  Jw (휠 도면 + 모터 회전자 추정)
"""
import math, sys

W0 = 9.43            # 흔들기 실험 [rad/s]
JW = 3.45e-5 + 3e-6  # 휠(Ø60x10 AL) + 모터 회전자 추정 [kg m^2]


def load(path):
    hdr, rows = {}, []
    for line in open(path):
        if line.startswith("#"):
            for kv in line[1:].split():
                if "=" in kv:
                    k, v = kv.split("="); hdr[k] = int(v)
        elif line[0].isdigit():
            try:
                v = [int(x) for x in line.split(",")]
            except ValueError:
                v = None
            if v and len(v) == 4 and v[0] == len(rows):
                rows.append(v)
            elif rows:                                    # 깨진 줄: 앞 값으로 채움
                p = rows[-1]; rows.append([len(rows), p[1], p[2], p[3]])
    ts = hdr["ts_us"] * 1e-6
    th = [r[1] * 2 * math.pi / hdr["pend_cpr"] for r in rows]
    ph = [r[2] * 2 * math.pi / hdr["wheel_cpr"] for r in rows]
    V = [r[3] / 1000 for r in rows]
    return ts, th, ph, V


def deriv(x, ts, h=8):
    """중심 차분 (±h 샘플) — 엔코더 양자화 노이즈 완화"""
    n = len(x)
    return [(x[min(i + h, n - 1)] - x[max(i - h, 0)]) / ((min(i + h, n - 1) - max(i - h, 0)) * ts) for i in range(n)]


def lsq(cols, y):
    """정규방정식 최소제곱 (열 2~3개)"""
    m = len(cols)
    A = [[sum(a * b for a, b in zip(cols[i], cols[j])) for j in range(m)] for i in range(m)]
    b = [sum(a * c for a, c in zip(cols[i], y)) for i in range(m)]
    for i in range(m):                       # 가우스 소거
        p = A[i][i]
        for j in range(i, m): A[i][j] /= p
        b[i] /= p
        for r in range(m):
            if r != i:
                f = A[r][i]
                for j in range(i, m): A[r][j] -= f * A[i][j]
                b[r] -= f * b[i]
    return b


def analyse(path):
    ts, th, ph, V = load(path)
    n = len(th)
    thd, w = deriv(th, ts), deriv(ph, ts)
    wabs = [a + b for a, b in zip(thd, w)]            # 휠 절대 각속도
    # (1) 각운동량:  thd + r (thd + w) = -w0^2 ∫ sin(th)  →  r = Jw/J
    S, acc = [], 0.0
    for x in th:
        acc += math.sin(x) * ts; S.append(acc)
    y = [-W0 * W0 * s - a for s, a in zip(S, thd)]
    r = lsq([wabs], y)[0]
    J = JW / r
    # (2) 휠 운동방정식 적분:  Jw*wabs = a ∫V - b ∫w - c ∫sign(w)   (a = k/R, b = k^2/R)
    IV, Iw, Is = [], [], []
    a1 = a2 = a3 = 0.0
    for v, ww in zip(V, w):
        a1 += v * ts; a2 += ww * ts; a3 += (1 if ww > 1 else -1 if ww < -1 else 0) * ts
        IV.append(a1); Iw.append(-a2); Is.append(-a3)
    a, b, c = lsq([IV, Iw, Is], [JW * x for x in wabs])
    k = b / a; R = k / a
    # 적합도: (2) 를 시뮬레이션해서 휠 속도 비교
    sim, e2, ss = 0.0, 0.0, 0.0
    for i in range(n):
        if i:
            tau = a * V[i - 1] - b * w[i - 1] - c * (1 if w[i - 1] > 1 else -1 if w[i - 1] < -1 else 0)
            sim += tau / JW * ts
        e2 += (sim - wabs[i]) ** 2; ss += wabs[i] ** 2
    on = sum(1 for v in V if v > 0)
    print(f"{path}")
    print(f"  최대 휠 속도 {max(w):.0f} rad/s ({max(w)*60/2/math.pi:.0f} rpm),  진자 최대 편향 {math.degrees(min(th)):.1f}°")
    print(f"  Jw/J = {r:.5f}  →  J = {J:.6f} kg·m²,  mgl = J·w0² = {J*W0*W0:.4f} N·m")
    print(f"  모터: k = {k:.4f} N·m/A (= V·s/rad),  R = {R:.2f} Ω,  휠 쿨롱 마찰 c = {c*1000:.2f} mN·m")
    print(f"  휠 속도 재현 오차 {100*math.sqrt(e2/ss):.1f}%   (펄스 {on} ms, {V[0]:.1f} V)")
    return J, k, R, c


if __name__ == "__main__":
    res = [analyse(p) for p in sys.argv[1:]]
    if len(res) > 1:
        avg = [sum(x[i] for x in res) / len(res) for i in range(4)]
        print(f"평균: J = {avg[0]:.6f} kg·m², mgl = {avg[0]*W0*W0:.4f} N·m, k = {avg[1]:.4f}, R = {avg[2]:.2f} Ω, c = {avg[3]*1000:.2f} mN·m")
