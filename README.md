# DJI RS 3 Pro — PC 제어 + GPS 방향 지향 (C++)

PC에서 DJI RS 3 Pro 짐벌을 제어하고, **현재 자세(헤딩)와 목표 GPS 좌표**를
파라미터로 받아 짐벌을 목표 방향으로 회전시키는 C++ 라이브러리입니다.

DJI R SDK(Ronin SDK) 프로토콜을 CAN 버스로 직접 구현했습니다.
(RS 3 Pro의 RSS/포커스 모터 포트 ↔ USB-CAN 어댑터, 1 Mbit/s)

> 참고: "클래스 형태"가 요구사항이어서 C++로 작성했습니다. C++ 클래스는
> C 언어에는 없는 개념이므로 순수 C로는 동일한 형태가 불가능하지만,
> 프로토콜 계층(CRC, 프레임)은 C 스타일에 가깝게 작성되어 있어 C 포팅이
> 쉽습니다.

## 구성

```
include/rs3/
  crc.h                CRC-16(시드 0x496C) / CRC-32(시드 0x564F580A)
  protocol.h           R SDK 프레임 인코더/파서 (SOF 0xAA, CmdSet 0x0E)
  link.h               전송 계층 추상 인터페이스
  socketcan_link.h     Linux SocketCAN 구현 (TX 0x223 / RX 0x222)
  geo.h                GPS 방위각·거리·고도각 계산
  gimbal_controller.h  짐벌 제어 클래스 (위치/속도/자세조회/GPS 지향)
src/                   구현
examples/point_to_gps.cpp  실행 예제
examples/opencv/       OpenCV C++ 학습 예제 (별도 README 참고)
tests/selftest.cpp     하드웨어 없이 도는 자체 테스트
```

## 빌드

```bash
cmake -B build && cmake --build build
ctest --test-dir build        # 하드웨어 불필요
```

OpenCV(`libopencv-dev`)가 설치되어 있으면 [OpenCV 예제](examples/opencv/README.md)
(`ocv_*` 타겟)도 함께 빌드됩니다. 없으면 자동으로 건너뜁니다.

## 하드웨어 연결

1. RS 3 Pro의 RSS(포커스 모터) 포트를 USB-CAN 어댑터에 연결 (CAN_H/CAN_L).
2. 짐벌 설정에서 R SDK(개발자) 프로토콜 활성화.
3. Linux에서 CAN 인터페이스 활성화:

```bash
sudo ip link set can0 up type can bitrate 1000000
```

## 사용법

```cpp
#include "rs3/gimbal_controller.h"
#include "rs3/socketcan_link.h"

auto link = std::make_shared<rs3::SocketCanLink>();
link->open("can0");
rs3::GimbalController gimbal(link);

// 파라미터로 주어지는 값들
rs3::GpsPosition self{37.5665, 126.9780, 30.0};   // 내 위치 (위도, 경도, 고도)
rs3::Attitude platform{90.0, 0.0, 0.0};           // 플랫폼 자세 (헤딩=동쪽)
rs3::GpsPosition target{37.5700, 126.9820, 60.0}; // 목표 GPS

// 목표 방향으로 회전: 방위각 - 헤딩 = 짐벌 yaw, 고도차 → pitch
auto cmd = gimbal.pointAtGps(self, platform, target, /*timeSec=*/1.0);

// 저수준 명령도 직접 사용 가능
gimbal.setPosition({/*yaw=*/45.0, 0.0, /*pitch=*/-10.0}, /*absolute=*/true, 1.0);
gimbal.setSpeed(/*yaw=*/10.0, 0.0, 0.0);   // °/s
auto att = gimbal.getAttitude();           // 현재 짐벌 자세 조회
```

### 좌표계 가정

- 짐벌의 절대 yaw 0°(리센터 위치)가 플랫폼 전방과 정렬되어 있다고 가정합니다.
- 계산식: `짐벌 yaw = wrap180(목표 방위각 − 플랫폼 헤딩)`,
  `짐벌 pitch = 고도각(고도차/지표거리) − 플랫폼 pitch`
- 방위각은 진북 기준 시계방향(0–360°), 구면(하버사인) 모델 사용.

### 예제 실행

```bash
./build/point_to_gps can0  37.5665 126.9780 30  90 0 0  37.5700 126.9820 60
#                    CAN   ─── 내 GPS ───      헤딩 P R  ──── 목표 GPS ────
```

## 프로토콜 요약 (DJI R SDK)

| 항목 | 값 |
|---|---|
| 프레임 | `AA \| len(10bit)+ver \| cmdType \| enc \| res×3 \| seq \| CRC16 \| CmdSet CmdID payload \| CRC32` |
| 위치 제어 | CmdSet 0x0E, CmdID 0x00 — yaw/roll/pitch int16(0.1°), ctrl(bit0=절대), time(0.1s) |
| 속도 제어 | CmdSet 0x0E, CmdID 0x01 — yaw/roll/pitch int16(0.1°/s), ctrl 0x88 |
| 자세 조회 | CmdSet 0x0E, CmdID 0x02 — 응답: ret + yaw/roll/pitch int16(0.1°) |
| CAN ID | 송신 0x223, 수신 0x222, 8바이트 단위 분할 |
