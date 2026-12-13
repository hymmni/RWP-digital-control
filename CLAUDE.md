# 인수인계: 리액션 휠 진자 텀프로젝트

작업물은 모두 `ReactionWheelPendulum/`에 있고 이 폴더만으로 빌드된다. ST 라이브러리는 그 안의 `sdk/`에 있다. `Doc/`은 MCU 데이터시트, `Hardware/`는 보드 회로도다. WeAct 원본 예제는 정리하면서 지웠고, 필요하면 커밋 `7547750`에서 꺼낼 수 있다.
설치, 빌드, 굽기, 실행 방법은 `ReactionWheelPendulum/README.md`에 있다.

## 사용자와 일하는 방식
- 한국어로, 쉬운 말로 설명한다. STM32는 처음이지만 값을 직접 바꿔 보고 싶어 한다. 고칠 파일과 줄, 명령을 실행할 폴더를 정확히 알려 준다.
- 커밋과 푸시는 요청받았을 때만 한다. 이 저장소는 **공개**다. 이메일, 노션 주소, 발표자료 같은 개인 자료를 넣지 않는다.
- 굽기는 사용자가 BOOT0 + NRST를 눌러야 시작할 수 있다. 디버거(ST-Link)는 없다.
- 시뮬레이션 결과와 실제 보드 결과를 항상 구분해서 말한다.

## 과제와 정해진 방향
디지털 제어 과목 텀프로젝트 Step 3 (HW 구현): 스윙업, 스윙업+안정화 Simulink, 제어기 이산화와 아날로그 비교, 실제 HW 구현. 이전 보고서에 추가해 제출하고 발표한다. 추가 점수: wind-up 제어, MBD(RecurDyn/ADAMS), 기타.

- **중심은 Simulink의 디지털 PID를 실제 보드에 그대로 구현하고 비교하는 것.**
- **수업에서 배운 내용으로만 설명한다** (Emulation, Forward/Backward Euler, Tustin, ZOH, f_s ≥ 20 f_B, z평면 안정성, 양자화, 타이머 인터럽트). LQR은 수업에서 다루지 않아 보고서에 넣지 않는다. 펌웨어의 상태 피드백(`p` 키)은 장치 점검용이다.
- 발표자료 PID(P 340, I 880, D 20, N 100, 1 ms, Forward Euler, 입력은 φ = θ − π)에 휠 속도 피드백(Kw 0.1)과 적분 제한(±1 V)을 처음부터 더한다. 발표자료 PID만으로는 시뮬레이션에서 항상 휠이 과속한다. 이것은 "개선 전" 비교로만 쓴다.
- 보고서에서 Kw 항은 "휠 속도 피드백(P제어)"이라고 부른다. 예전 Simulink 파일의 블록 이름 "Assist"는 쓰지 않는다.
- 자세한 근거는 `ReactionWheelPendulum/docs/2026-12-13-simulink-pid-design.md`.

## 현재 상태 (2026-12-13)
- 끝남: 펌웨어 PID, 자동 재스윙업, 버튼만으로 동작, 실제 보드에서 확인.
  - `pid5_clean.csv`: 4.9 s에 균형, 손대지 않고 82 s 유지, 각도 실효값 0.06°.
  - `pid4.csv`: 손으로 3번 넘어뜨렸고 1.7~2.3 s 만에 다시 섬.
- **다음 할 일**
  1. MATLAB이 있는 PC에서 `matlab/`의 `rwp_real_build`, `rwp_real_compare('../pid5_clean.csv')` 실행. **실제 Simulink에서는 한 번도 실행하지 않았다.** 블록 연결과 식은 Simulink 함수를 흉내 낸 Octave 환경에서 확인했다. 첫 실행에서 블록/설정 이름이나 버전 문제로 오류가 날 수 있다.
  2. 결과 그래프로 보고서와 PPT에 Step 3 추가. PPT 원본(`RWP_2차_정리본.pptx`)과 예전 Simulink 파일(`RWP_PID_Block.zip`)은 저장소에 없으므로 사용자에게 받는다.

## 하드웨어
- **전체 배선표: `ReactionWheelPendulum/docs/wiring.md`** (전원, GND, 엔코더 선, 연결 확인 방법).
- 보드 WeAct STM32C552CET6, 드라이버 DRV8874 모듈, 진자 엔코더 8192 카운트/회전, 휠 모터 MB-3866E (24 V, 정격 약 0.68 A, 엔코더 800 카운트/회전).
- 핀: EN=PA8(PWM 20 kHz), PH=PB12, SEP(nSLEEP)=PB13, FUT(nFAULT)=PB14, 진자 엔코더 PA15/PB3(TIM2), 휠 엔코더 PB4/PB5, KEY=PA0, LED=PE2. 모듈의 POE와 IOE는 GND, VREF는 3.3 V, CS는 연결 안 함.
- 부호: 정면에서 반시계가 +. 진자 +1, 휠 −1, 모터 +1.
- 실측값: ω0 9.43 rad/s, J 0.00493, mgl 0.4385, Jr 3.75e-5(도면+추정), kt=ke 0.0468, R 11.24 Ω(멀티미터로 OUT1–OUT2를 4번 잰 값은 11.1~15.1 Ω). `config.h`, `sim/sim.c`, `matlab/rwp_real_params.m`에 같은 값이 있으니 바꿀 때 함께 바꾼다.
- ADAMS 모델의 질량은 실제보다 약 6.6배 크므로 쓰지 않는다.

## 문제가 생기면
- **잡자마자 넘어짐**: 먼저 파워서플라이 전류 상한을 의심한다. `python3 tools/analyze_log.py 로그.csv`의 "24 V 명령 때 실제 전류"가 기대값보다 한참 낮고 일정하면 상한이다. 0.5~0.7 A에서 실패했고 1.25 A 이상에서 성공했다. 로그의 u는 명령값이지 실제 전압이 아니다.
- **각도 기준이 틀어짐**: 예전에 모터 전류 노이즈로 진자 엔코더가 잘못 세어 기준이 약 180° 틀어졌다. TIM2 입력 필터(약 7 µs)로 해결했다. 재발하면 `# ENCODER JUMP` 메시지를 보고, 진자를 손으로 잡은 채 모니터의 `n` 키(노이즈 시험)를 쓴다.
- **모터가 안 돎**: PA8 점퍼선이 끊어졌던 적이 있다.
- 소프트웨어에는 전류 제한이 없다. 모터 저항 때문에 정지 상태 24 V에서 약 2.1 A까지 흐른다.

## 코드를 고친 뒤 확인
`ReactionWheelPendulum/`에서 (`sim/build`가 없으면 `mkdir -p sim/build`):
```bash
gcc -O2 -Wall -Wextra -o sim/build/sim sim/sim.c App/control.c -lm
./sim/build/sim && ./sim/build/sim off && ./sim/build/sim hit    # PASS, 7/7, 60/60
cmake --build build                                               # 경고 없이
```
`control.c`의 스윙업/모드 전환을 바꾸면 `matlab/rwp_supervisor.m`도, PID 값을 바꾸면 `matlab/rwp_real_params.m`도 같이 바꾼다.
