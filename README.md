# 리액션 휠 진자: 디지털 PID

WeAct STM32C552 코어보드로 리액션 휠 진자를 스윙업해서 세운다. 제어기는 1 kHz 디지털 PID이고, 같은 제어기를 Simulink로도 만든다.

## 새 우분투 PC에서 시작하기

```bash
git clone https://github.com/hymmni/RWP-digital-control.git
cd RWP-digital-control
bash tools/setup_ubuntu.sh        # 컴파일러, dfu-util, USB 권한 (sudo 비밀번호 필요)

cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/arm-none-eabi.cmake
cmake --build build

mkdir -p sim/build
gcc -O2 -o sim/build/sim sim/sim.c App/control.c -lm
./sim/build/sim                   # 마지막 줄이 PASS 면 준비 끝
```

빌드에 필요한 파일은 ST 라이브러리까지 모두 이 저장소 안에 있다. MCU 데이터시트와 보드 회로도는 [WeAct 보드 저장소](https://github.com/WeActStudio/WeActStudio.STM32C5_48Pin_CoreBoard)에 있다.

## 굽기

1. USB-C로 연결하고 **BOOT0를 누른 채 NRST를 눌렀다 뗀다.**
2. `cmake --build build --target flash`
3. `File downloaded successfully`가 나오면 성공. 그 뒤의 `Error during download get_status`는 보드가 재시작하면서 나오는 것이라 무시한다.

## 실행

1. 파워서플라이 **24 V, 전류 상한 1.5 A 이상** (2~2.5 A 권장). 상한이 낮으면 잡자마자 넘어진다.
2. 진자를 아래로 가만히 늘어뜨리고 NRST를 누른다. 이 위치가 각도 기준이 된다.
3. KEY 버튼으로 시작, 다시 누르면 정지. PC 없이도 된다 (보드용 5 V 전원은 필요).

**떨어지면 스스로 다시 스윙업한다. 손대기 전에 반드시 KEY로 멈출 것.**

| LED | 뜻 |
|---|---|
| 천천히 깜빡 | 대기 |
| 빠르게 깜빡 | 스윙업 |
| 켜짐 | 균형 |
| 아주 빠르게 깜빡 | 고장으로 정지 (KEY로 다시 시작) |

```bash
python3 tools/monitor.py --log run1.csv     # 실시간 표 + 저장 (키 설명은 화면 아래)
python3 tools/analyze_log.py run1.csv       # 유지 시간, 흔들림, 실제 모터 전류 요약
```

## 폴더

| 위치 | 내용 |
|---|---|
| `App/config.h` | **모든 설정값.** PID 게인은 여기서 바꾼다 |
| `App/control.c` | 제어기. `pid_law()`가 디지털 PID, `update_mode()`가 모드 전환 |
| `App/main.c`, `hw.c`, `usb_cdc.c` | 버튼/LED/로그, 핀과 타이머, USB 시리얼 |
| `sim/sim.c` | 같은 `control.c`를 PC에서 시험. `sim`, `sim hit`(치기 60가지), `sim off`(각도 기준 오차) |
| `matlab/` | Simulink 모델 생성과 비교 ([README](matlab/README.md)) |
| `Core/`, `sdk/` | 클럭 등 시스템 초기화, ST 라이브러리. 고칠 일 없음 |
| `docs/` | [배선표](docs/wiring.md), 설계안과 실험 결과 |
| `*.csv` | 실험 로그. 보고서용은 `pid5_clean.csv`(82초 연속 균형), `pid4.csv`(손으로 3번 넘어뜨림) |
