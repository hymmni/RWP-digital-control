# RWP-digital-control

리액션 휠 진자(Reaction Wheel Pendulum)를 STM32C552로 스윙업해서 세우는 디지털 제어 텀프로젝트. Simulink의 디지털 PID를 실제 보드에 구현하고 결과를 비교한다.

| 위치 | 내용 |
|---|---|
| [`ReactionWheelPendulum/`](ReactionWheelPendulum/README.md) | 펌웨어, PC 시뮬레이션, Simulink 스크립트, 실험 로그. **설치와 사용법은 여기** |
| [`ReactionWheelPendulum/docs/wiring.md`](ReactionWheelPendulum/docs/wiring.md) | 배선표 |
| `Doc/` | STM32C552 데이터시트 |
| `Hardware/` | WeAct 코어보드 회로도 |

보드 자료와 ST 라이브러리의 출처: [WeActStudio.STM32C5_48Pin_CoreBoard](https://github.com/WeActStudio/WeActStudio.STM32C5_48Pin_CoreBoard)
