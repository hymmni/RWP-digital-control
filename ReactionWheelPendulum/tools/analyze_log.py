#!/usr/bin/env python3
"""monitor.py --log 로 저장한 CSV 를 요약한다.

    python3 tools/analyze_log.py pid5.csv

- 시작/정지/넘어짐 같은 메시지와 모드가 바뀐 시각
- 균형 구간마다 유지 시간, 각도 흔들림, 최대 휠 속도
- 최대 전압(24 V)을 명령했을 때 "실제로" 흐른 모터 전류
  (휠 엔코더로 잰 가속도에서 계산. 로그의 u 는 명령값이라 실제 전압과 다를 수 있음)
  → 이 값이 일정하게 낮으면 파워서플라이 전류 상한(CC)에 걸린 것
추가 설치 필요 없음.
"""
import math
import sys

# 실측 식별값 (sim/sim.c, matlab/rwp_real_params.m 과 같음)
KT, R, JW = 0.0468, 11.24, 3.75e-5
CW, BW = 0.0024, 5e-6
PEND, WHEEL = 2 * math.pi / 8192, -2 * math.pi / 800     # 카운트 → rad (부호 포함)
MODES = {-1: "엔코더 테스트", 0: "대기", 1: "스윙업", 2: "균형", 3: "고장"}


def load(path):
    rows, notes = [], []
    for line in open(path, encoding="utf-8", errors="replace"):
        line = line.strip()
        if line.startswith("#"):
            notes.append((rows[-1][0] if rows else 0.0, line))
            continue
        try:
            v = [int(x) for x in line.split(",")]
        except ValueError:
            continue
        if len(v) == 8:      # t[s], mode, 진자 카운트, 휠 카운트, theta[deg], theta_dot, 휠 속도, u[V]
            rows.append((v[0] / 1000, v[1], v[2], v[3], math.degrees(v[4] / 1000), v[5] / 1000, v[6], v[7] / 1000))
    return rows, notes


def speed(rows, i, col, scale):
    return (rows[i + 1][col] - rows[i - 1][col]) * scale / (rows[i + 1][0] - rows[i - 1][0])


def current(rows, i):
    """휠의 절대 가속도 → 모터 토크 → 실제 전류 [A]"""
    dt = rows[i + 1][0] - rows[i - 1][0]
    w = speed(rows, i, 3, WHEEL)
    acc = (speed(rows, i + 1, 3, WHEEL) - speed(rows, i - 1, 3, WHEEL)
           + speed(rows, i + 1, 2, PEND) - speed(rows, i - 1, 2, PEND)) / dt
    return (JW * acc + CW * math.tanh(w / 0.5) + BW * w) / KT


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    rows, notes = load(sys.argv[1])
    if not rows:
        sys.exit("데이터가 없습니다.")
    print(f"{sys.argv[1]}: {rows[0][0]:.1f} ~ {rows[-1][0]:.1f} s")
    for t, text in notes:
        print(f"  {t:8.2f} s  {text}")

    print("\n균형 구간")
    i, found = 0, False
    while i < len(rows):
        if rows[i][1] != 2:
            i += 1
            continue
        j = i
        while j < len(rows) and rows[j][1] == 2:
            j += 1
        found = True
        part = rows[i:j]
        end = MODES.get(rows[j][1], "?") if j < len(rows) else "로그 끝"
        print(f"  {part[0][0]:8.2f} s 부터 {part[-1][0] - part[0][0]:6.2f} s 유지 → {end}"
              f" | 잡은 각도 {part[0][4]:5.1f}°, 최대 휠 {max(abs(r[6]) for r in part)} rad/s")
        calm = [r[4] for r in part if r[0] > part[0][0] + 3]
        if calm:
            rms = math.sqrt(sum(a * a for a in calm) / len(calm))
            print(f"             3 s 뒤부터 각도 실효값 {rms:.3f}°, 최대 {max(map(abs, calm)):.2f}°")
        # 24 V 명령이 60 ms 넘게 이어지고, 역기전력으로 저절로 줄어드는 구간이 아닌 곳만 본다
        sat = []
        for k in range(max(i + 3, 2), min(j - 2, len(rows) - 2)):
            if all(abs(rows[m][7]) >= 23.9 for m in range(k - 3, k + 1)):
                expect = abs(rows[k][7] - KT * speed(rows, k, 3, WHEEL)) / R
                if expect > 1.0:
                    sat.append((abs(current(rows, k)), expect))
        if len(sat) >= 4:
            real = sorted(s[0] for s in sat)[len(sat) // 2]
            expect = sorted(s[1] for s in sat)[len(sat) // 2]
            warn = "  ← 파워서플라이 전류 상한을 확인할 것 (1.25 A 이상 필요)" if real < 1.1 and real < 0.75 * expect else ""
            print(f"             24 V 명령 때 실제 전류 {real:.2f} A (24 V 가 다 걸리면 {expect:.2f} A){warn}")
        i = j
    if not found:
        print("  없음")


if __name__ == "__main__":
    main()
