# Simulink 모델 (실제 장치 값)

보드의 `App/control.c`와 같은 제어기를 Simulink로 만든 것이다.

## 실행

이 폴더(`ReactionWheelPendulum/matlab`)를 통째로 MATLAB이 있는 PC에 복사하고, MATLAB의 현재 폴더를 이 폴더로 바꾼 뒤:

```matlab
rwp_real_build                   % .slx 세 개 생성 (한 번만)
rwp_real_compare                 % 시뮬레이션 비교 그래프 → results 폴더
rwp_real_compare('pid5_clean.csv')   % 보드 로그까지 비교
```

`pid5_clean.csv`도 이 폴더에 같이 복사한다. `pid5.csv`(2026-12-13 실험)에서 시작부터 손으로 치기 직전까지만 잘라낸 파일이다.
새 로그는 보드가 연결된 PC에서 `python3 tools/monitor.py --log 이름.csv`로 저장한다.
`rwp_real_build`를 다시 실행하면 `.slx`를 새로 덮어쓴다. 블록을 직접 고쳤다면 다른 이름으로 저장할 것.

| 파일 | 내용 |
|---|---|
| `rwp_real_params.m` | 모든 값. **바꿀 때는 여기만** (PID 값은 `App/config.h`와 같게) |
| `rwp_supervisor.m` | 스윙업과 모드 전환 (MATLAB Function 블록에 들어감) |
| `rwp_real_build.m` | 모델 생성 |
| `rwp_real_run.m` | 모델 한 번 실행 |
| `rwp_real_compare.m` | 비교와 그래프 |

아날로그와 디지털 모델은 스윙업/모드 전환이 같고(둘 다 1 ms마다 실행), **균형 PID와 측정 방법만 다르다.**

| | 아날로그 | 디지털 |
|---|---|---|
| PID | 연속 적분기 | Forward Euler 차분방정식 |
| 각도, 속도 | 이상적인 센서 | 엔코더 분해능 + 차분 + 저역통과 필터 |

## 나와야 하는 값

Simulink 없이 블록 연결을 그대로 따라 계산한 값이다. Simulink는 적분 방법이 달라서 조금 다를 수 있다.

| 비교 | 값 |
|---|---|
| 0. 내장 PID 블록과의 차이 | 거의 0 (1e-6 V 미만) |
| 1. 스윙업 후 균형 시작 | 아날로그, 디지털 모두 약 6 s |
| 1-2. 균형만: 최대 휠 속도 | 아날로그 118, 디지털 117 rad/s |
| 2. 샘플링 주기 | 1, 10 ms 정상 / 20 ms 서 있지만 전압이 ±24 V로 떨림 / 25 ms 넘어짐 |
| 3. 실제 보드 (`pid5_clean.csv`) | 균형 시작: 시뮬레이션 약 6.1 s, 실제 4.9 s / 최대 휠: 177, 274 rad/s |
| 4. 기준 오차 0.2° | 발표자료 PID: 약 4.4 s에 휠 과속 / 개선 후: 약 50 rad/s로 유지 |

- 1번에서 두 모델의 시각이나 휠 속도가 다르면 스윙업 때문이다. 스윙업은 작은 속도 차이에도 "몇 번째 흔들림에서 잡는지"가 달라진다. PID의 이산화 효과는 1-2번으로 비교한다.
- 2번은 미분 필터 극점 `z = 1 - N*Ts`로 설명된다. 20 ms에서 -1, 25 ms에서 -1.5다.

## 자동 생성이 안 될 때

- **"MATLAB Function 블록에 코드를 넣지 못했습니다"**: 오류가 난 모델 창에서 `Controller` 안의 `Supervisor`를 더블클릭하고 `rwp_supervisor.m` 내용을 전부 붙여넣는다. 이 경우 남은 선 연결도 직접 해야 하므로, 먼저 오류 메시지를 알려 주면 스크립트를 고치는 편이 빠르다.
- **컴파일러가 없다는 오류**: MATLAB의 Add-On Explorer에서 "MinGW-w64 C/C++ Compiler"를 설치한다.
- `Simulink.SimulationInput`을 쓰므로 R2017a 이상이 필요하다.
