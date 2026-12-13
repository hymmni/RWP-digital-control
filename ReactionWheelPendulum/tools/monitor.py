#!/usr/bin/env python3
"""리액션 휠 진자 실시간 모니터 (터미널 표)

    python3 tools/monitor.py                     # 보드 포트 자동 (ttyACM 번호가 바뀌어도 OK)
    python3 tools/monitor.py --log run1.csv      # 받은 데이터를 CSV 로 저장 (그래프/보고서용)
    python3 tools/monitor.py --port /dev/ttyACM1

키:  s = 시작/정지   x = 즉시 정지   + / - = 모터 방향 테스트 (대기 상태에서만)   q = 종료
     z = 지금 위치를 "아래" 로 다시 잡기 (진자가 아래에 멈춰 있을 때)
     p = 균형 제어기 바꾸기 (PID ↔ 상태 피드백, 대기 상태에서만)
     i = 시스템 식별 실험 (진자가 아래에 정지해 있을 때) → id_YYYYmmdd_HHMMSS.csv 로 저장
추가 설치 필요 없음 (Python 기본 모듈만 사용).
보드 펌웨어의 CSV 형식: t_ms,mode,pend_cnt,wheel_cnt,theta_mrad,theta_dot_mrad_s,wheel_rad_s,u_mV
"""
import argparse
import os
import re
import select
import sys
import termios
import time
import tty
import unicodedata

HERE = os.path.dirname(os.path.abspath(__file__))
CONFIG_H = os.path.join(HERE, "..", "App", "config.h")
MODES = {-1: "엔코더 테스트", 0: "대기 (IDLE)", 1: "스윙업", 2: "균형", 3: "고장 (FAULT)"}
HEADER = "t_ms,mode,pend_cnt,wheel_cnt,theta_mrad,theta_dot_mrad_s,wheel_rad_s,u_mV"


def read_config():
    """config.h 에서 엔코더 분해능과 부호를 읽는다 (바꾸면 자동 반영)."""
    cfg = {"PEND_ENC_CPR": 8192, "WHEEL_ENC_CPR": 800, "PEND_ENC_SIGN": 1, "WHEEL_ENC_SIGN": 1}
    try:
        text = open(CONFIG_H, encoding="utf-8").read()
        for key in cfg:
            m = re.search(rf"#define\s+{key}\s+\(?\s*([+-]?\d+)", text)
            if m:
                cfg[key] = int(m.group(1))
    except OSError:
        pass
    return cfg


def width(s):
    return sum(2 if unicodedata.east_asian_width(c) in "WF" else 1 for c in s)


def pad(s, w, right=False):
    gap = " " * max(0, w - width(s))
    return gap + s if right else s + gap


def open_port(path):
    fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
    attr = termios.tcgetattr(fd)
    attr[0] = 0                                   # iflag
    attr[1] = 0                                   # oflag
    attr[2] = termios.CS8 | termios.CREAD | termios.CLOCAL
    attr[3] = 0                                   # lflag (raw)
    attr[4] = attr[5] = termios.B115200
    termios.tcsetattr(fd, termios.TCSANOW, attr)
    termios.tcflush(fd, termios.TCIFLUSH)
    return fd


class Speed:
    """카운트 변화량으로 회전 속도 계산 (엔코더 테스트 모드용)"""
    def __init__(self):
        self.prev = None
        self.rpm = 0.0

    def update(self, t_ms, count, cpr):
        if self.prev is not None:
            dt = (t_ms - self.prev[0]) / 1000.0
            if dt > 0:
                rpm = (count - self.prev[1]) / cpr / dt * 60.0
                self.rpm += 0.3 * (rpm - self.rpm)
        self.prev = (t_ms, count)
        return self.rpm


def draw(port, d, cfg, msgs, rate, logfile):
    # 부호 적용: config.h 의 *_ENC_SIGN (정면에서 반시계 = +)
    pc = d["pend_cnt"] * cfg["PEND_ENC_SIGN"]
    wc = d["wheel_cnt"] * cfg["WHEEL_ENC_SIGN"]
    p_deg = pc * 360.0 / cfg["PEND_ENC_CPR"]
    w_deg = wc * 360.0 / cfg["WHEEL_ENC_CPR"]
    running = d["mode"] >= 0

    rows = [
        ("카운트 (누적)", f"{pc:>12d}", f"{wc:>12d}"),
        ("각도 (전원 켠 위치 기준)", f"{p_deg:>+11.1f}°", f"{w_deg:>+11.1f}°"),
        ("회전 수", f"{p_deg / 360:>+12.3f}", f"{w_deg / 360:>+12.3f}"),
        ("속도 [rpm]", f"{d['pend_rpm']:>+12.1f}", f"{d['wheel_rpm']:>+12.1f}"),
    ]
    if running:
        rows.append(("제어기 각도 (0 = 똑바로)", f"{d['theta_mrad'] / 1000 * 57.2958:>+11.1f}°", ""))
        rows.append(("제어기 각속도 [rad/s]", f"{d['theta_dot_mrad_s'] / 1000:>+12.2f}",
                     f"{d['wheel_rad_s']:>+12d}"))

    c0, c1, c2 = 28, 14, 14
    line = "+" + "-" * (c0 + 2) + "+" + "-" * (c1 + 2) + "+" + "-" * (c2 + 2) + "+"
    out = ["\033[H\033[2J",
           f" 리액션 휠 진자 모니터   {os.path.realpath(port)}   {rate:4.0f} 줄/s",
           " 키:  s 시작/정지   x 즉시 정지   + / - 모터 방향 테스트   h 계속 돌리기   d 진단   i 식별 실험   z 기준 다시 잡기   n 노이즈 테스트   p 제어기 바꾸기   q 종료",
           f" 모드: \033[1m{MODES.get(d['mode'], d['mode'])}\033[0m"
           + (f"    모터 전압: {d['u_mV'] / 1000:+.2f} V" if running else ""),
           "", line,
           f"| {pad('', c0)} | {pad('진자 엔코더', c1, True)} | {pad('휠 엔코더', c2, True)} |",
           line]
    for name, a, b in rows:
        out.append(f"| {pad(name, c0)} | {pad(a, c1, True)} | {pad(b, c2, True)} |")
    out.append(line)
    out.append(f" 분해능: 진자 {cfg['PEND_ENC_CPR']} cnt/rev, 휠 {cfg['WHEEL_ENC_CPR']} cnt/rev,"
               f"  부호: 진자 {cfg['PEND_ENC_SIGN']:+d}, 휠 {cfg['WHEEL_ENC_SIGN']:+d}  (App/config.h)")
    out.append(" 모든 값은 부호 적용됨: 정면에서 볼 때 반시계 방향 = +")
    if logfile:
        out.append(f" 저장 중: {logfile}")
    out.append("")
    out += [" " + m for m in msgs[-8:]]
    sys.stdout.write("\n".join(out) + "\n")
    sys.stdout.flush()


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--port", default="/dev/serial/by-id/usb-WeAct_Reaction_Wheel_Pendulum_RWP0001-if00",
                    help="기본값은 보드 고유 이름이라 /dev/ttyACM0, 1 ... 이 바뀌어도 찾아감")
    ap.add_argument("--log", help="받은 CSV 를 이 파일에 저장")
    args = ap.parse_args()

    cfg = read_config()
    log = open(args.log, "w", encoding="utf-8") if args.log else None
    if log:
        log.write(HEADER + "\n")
    msgs, buf, lines_n, rate_t, rate = [], b"", 0, time.time(), 0.0
    id_file, id_name, last_t = None, None, None
    d = None
    ps, ws = Speed(), Speed()
    fd = None
    last_draw = 0.0
    stdin_fd = sys.stdin.fileno()
    old_tty = termios.tcgetattr(stdin_fd) if os.isatty(stdin_fd) else None
    if old_tty:
        tty.setcbreak(stdin_fd)

    try:
        while True:
            if old_tty and select.select([stdin_fd], [], [], 0)[0]:
                key = os.read(stdin_fd, 1).decode(errors="ignore")
                if key == "q":
                    break
                key = {"=": "+", "_": "-"}.get(key, key)
                if key and key in "sx+-hdiznp" and fd is not None:
                    os.write(fd, key.encode())
                    msgs.append(f"보냄: {key}")
            if fd is None:
                try:
                    fd = open_port(args.port)
                    msgs.append(f"{args.port} 연결됨")
                except OSError as e:
                    sys.stdout.write(f"\r{args.port} 기다리는 중... ({e.strerror})   ")
                    sys.stdout.flush()
                    time.sleep(0.5)
                    continue
            try:
                chunk = os.read(fd, 4096)
            except BlockingIOError:
                chunk = b""
            except OSError:
                os.close(fd)
                fd = None
                msgs.append("연결 끊김, 다시 기다리는 중")
                continue
            if not chunk:
                time.sleep(0.01)
            buf += chunk
            while b"\n" in buf:
                raw, buf = buf.split(b"\n", 1)
                text = raw.decode("utf-8", "replace").strip()
                if not text:
                    continue
                if text.startswith("@"):                    # 식별 실험 데이터 (1 kHz)
                    if id_file:
                        id_file.write(text[1:] + "\n")
                    continue
                if text.startswith("#"):
                    if log:                                   # 메시지도 로그에 남김 (분석용)
                        log.write(text + "\n")
                    body = text.lstrip("# ")
                    if body.startswith("ID BEGIN"):
                        id_name = time.strftime("id_%Y%m%d_%H%M%S.csv")
                        id_file = open(id_name, "w", encoding="utf-8")
                        id_file.write("# " + body + "\n" + "k,pend_cnt,wheel_cnt,u_mV\n")
                        body = f"식별 데이터 받는 중 → {id_name}"
                    elif body.startswith("ID END") and id_file:
                        id_file.close()
                        id_file = None
                        body = f"식별 데이터 저장 완료: {id_name}"
                    msgs.append(body)
                    continue
                parts = text.split(",")
                if len(parts) != 8:
                    continue
                try:
                    v = [int(x) for x in parts]
                except ValueError:
                    continue
                if last_t is not None and not (0 <= v[0] - last_t < 5000):   # 깨진 줄 버림
                    last_t = v[0]
                    continue
                last_t = v[0]
                if log:
                    log.write(text + "\n")
                d = dict(zip(["t_ms", "mode", "pend_cnt", "wheel_cnt", "theta_mrad",
                              "theta_dot_mrad_s", "wheel_rad_s", "u_mV"], v))
                d["pend_rpm"] = ps.update(d["t_ms"], d["pend_cnt"] * cfg["PEND_ENC_SIGN"], cfg["PEND_ENC_CPR"])
                d["wheel_rpm"] = ws.update(d["t_ms"], d["wheel_cnt"] * cfg["WHEEL_ENC_SIGN"], cfg["WHEEL_ENC_CPR"])
                lines_n += 1
            now = time.time()
            if now - rate_t >= 1.0:
                rate, lines_n, rate_t = lines_n / (now - rate_t), 0, now
            if d and now - last_draw > 0.1:
                draw(args.port, d, cfg, msgs, rate, args.log)
                last_draw = now
    except KeyboardInterrupt:
        pass
    finally:
        if old_tty:
            termios.tcsetattr(stdin_fd, termios.TCSADRAIN, old_tty)
        if log:
            log.close()
        print()


if __name__ == "__main__":
    main()
