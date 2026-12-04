# ZetinSensors

ZETIN 교육봉사 로봇(마루아라지역아동센터)용 센서 라이브러리 — **2번 파트: IR · 초음파 · 컬러센서**

| 센서 | 클래스 | 교육 회차 | 기본 핀(임시) |
|---|---|---|---|
| TCRT5000 IR ×2 | `ZLineSensor` | 2회차 라인트레이싱 | A0(왼쪽), A1(오른쪽) |
| HC-SR04P 초음파 | `ZUltrasonic` | 3회차 장애물 | D2(TRIG), D4(ECHO) |
| TCS34725 컬러 | `ZColorSensor` | 4회차 신호등 | A4(SDA), A5(SCL) — I2C 고정 |

- **헤더 전용**(.cpp 없음), **Wire 외 외부 라이브러리 없음**
  → mBlock 확장에 `.h` 파일만 올리면 되도록 설계 (Adafruit 등 외부 라이브러리를 mBlock에 넣으면 컴파일이 깨지는 사례가 있어 피함)
- `ZetinSensorsMB.h` : 블록 1개 = 함수 1개로 연결되는 간단 함수 모음 (mBlock용)
- 검증: UNO(atmega328p) 대상 예제 6개 + mBlock 폴더 구조 흉내 스케치 컴파일 통과(경고 0), 가짜 하드웨어로 로직 테스트 25개 통과. **실물 테스트는 아직 안 함.**

---

## 설치 / 폴더 구조

```
ZetinSensors/
├─ library.properties
├─ src/
│  ├─ ZetinSensors.h      ← Arduino IDE에서 include
│  ├─ ZetinSensorsMB.h    ← mBlock용 간단 함수
│  ├─ ZetinPins.h         ← 핀 설정 (하드웨어팀 확정 후 여기만 수정)
│  ├─ ZLineSensor.h
│  ├─ ZUltrasonic.h
│  └─ ZColorSensor.h
├─ examples/
│  ├─ 01_IR_Monitor          IR 값 관찰 (2회차 시연, 배선 확인)
│  ├─ 02_IR_Calibrate        흰/검 측정 → 기준값·극성 추천
│  ├─ 03_Ultrasonic_Monitor  거리 관찰, 감지거리 정하기
│  ├─ 04_Color_Calibrate     RGB/비율 관찰, 바닥·빨강·초록 측정 → 기준값 추천
│  ├─ 05_SensorCheck_All     로봇 1대 센서 일괄 PASS/FAIL (양산·수업 전 점검)
│  └─ 06_MBlockStyle_Decision  mBlock용 함수로 짠 판단 로직 (신호등 > 장애물 > 라인)
└─ extras/mblock/BLOCKS.md    학생용 블록 설계 + mBlock 연동 방법·체크리스트
```

Arduino IDE: 폴더째 `문서/Arduino/libraries/` 에 복사 → IDE 재시작 → `File > Examples > ZetinSensors`

---

## 빠른 사용법

```cpp
#include <ZetinSensors.h>

ZLineSensor  line;    // A0, A1
ZUltrasonic  sonar;   // D2, D4
ZColorSensor color;   // I2C

void setup() {
  line.begin();  line.setThreshold(500);
  sonar.begin(); sonar.setMaxDistance(100);
  color.begin();                       // 24ms, gain 4x
}

void loop() {
  if (color.isRed()) { /* 정지 */ }
  else if (sonar.isObstacleWithin(15)) { /* 장애물 대응 */ }
  else switch (line.state()) {
    case ZLineSensor::ONLY_LEFT:  /* 왼쪽으로 */ break;
    case ZLineSensor::ONLY_RIGHT: /* 오른쪽으로 */ break;
    case ZLineSensor::BOTH:       /* 교차선/도착선 */ break;
    default:                      /* 직진 */ break;
  }
}
```

핀 바꾸기 (include **앞**에 define):
```cpp
#define ZS_PIN_US_TRIG 7
#define ZS_PIN_US_ECHO 8
#include <ZetinSensors.h>
```

---

## API

### ZLineSensor (IR ×2)
| 함수 | 설명 |
|---|---|
| `readLeft()` / `readRight()` / `readRaw(side)` | 아날로그값 0~1023 (4회 평균) |
| `isBlack(side)` / `leftOnLine()` / `rightOnLine()` | 검은 선 위인지 |
| `state()` | `NONE`(0) / `ONLY_LEFT`(1) / `ONLY_RIGHT`(2) / `BOTH`(3) |
| `lastSeen()` | 마지막으로 **한쪽만** 선을 본 방향 → 회피 후 라인 재탐색용 |
| `setThreshold(v)` / `setThreshold(side, v)` | 판별 기준값 |
| `setBlackIsHigh(bool)` | 모듈 극성 (기본 true: 검정=큰 값) |
| `setHysteresis(h)` | 기준값±h 구간에서는 직전 판별 유지 (기본 20) |
| `calibrate(wL, wR, bL, bR)` | 흰/검 값으로 기준값(중간값)·극성 자동 설정 |
| `calibrateStart/Sample/End()` | 라인 위를 쓸며 최소/최대 → 중간값 |

> 센서 배치는 **선을 두 센서 사이에 두는 방식**을 가정한 예제가 많습니다(둘 다 흰색 = 직진).
> 두 센서를 선 위에 두는 방식이어도 API는 그대로 쓰면 되고, 판단 조건만 반대로 짜면 됩니다. 센서 간격은 기구팀과 확정 필요.

### ZUltrasonic (HC-SR04P)
| 함수 | 설명 |
|---|---|
| `readCm()` | 거리(cm), 최근 3회 중간값. **물체가 없으면 최대거리** 반환 (0 아님) |
| `readRawCm()` | 1회 측정 (필터 없음) |
| `isObstacleWithin(cm)` | cm 이내 장애물 여부 (물체 없으면 항상 false) |
| `setMaxDistance(cm)` | 최대 측정거리 10~400 (기본 100) — 짧을수록 루프가 덜 멈춤 (100cm ≈ 최대 9ms) |
| `setMinInterval(ms)` | 이보다 자주 부르면 이전 값 반환 (기본 25ms, 잔향 간섭 방지) |

### ZColorSensor (TCS34725)
| 함수 | 설명 |
|---|---|
| `begin(ms=24, gain=GAIN_4X)` | 연결 성공 여부 반환. 실패해도 1초마다 자동 재연결 |
| `color()` / `isRed()` / `isGreen()` / `isColor(c)` | **확정된** 색 (같은 색 2회 연속) — 신호등 판단용 |
| `rawColor()` | 방금 측정한 색 (확정 전) |
| `redPercent()` / `greenPercent()` / `bluePercent()` | R+G+B 중 비율(%) — 학생 관찰용 |
| `red()` / `green()` / `blue()` / `clear()` | 원시값 / 밝기 |
| `setColorThreshold(color, %)` | 판별 기준 (기본 빨강 45, 초록 42, 파랑 45) |
| `setMinBrightness(c)` | 이보다 어두우면 NONE (기본 30) |
| `setStableCount(n)` | 몇 번 연속이어야 확정할지 (기본 2 ≈ 50ms) |
| `saturated()` | 값이 꽉 찼는지 → true면 gain 낮추기 |
| `setGain()` / `setIntegrationTime(ms)` | 감도 / 측정 시간 |

**판별 규칙** (학생에게 설명하기 쉬운 방식): 밝기가 충분하고, **가장 큰 색 채널의 비율이 기준값 이상**이면 그 색.
예) R 60% · G 20% · B 20% → 빨강이 가장 크고 45% 이상 → **빨강**

---

## 실물 테스트 순서 (부품 오면)

1. `05_SensorCheck_All` 업로드 → 4개 센서 모두 PASS 확인
2. `02_IR_Calibrate` → 실제 라인 테이프/바닥으로 기준값 확인 → `ZetinPins.h`의 `ZS_IR_DEFAULT_THRESHOLD` 갱신
3. `03_Ultrasonic_Monitor` → 실제 장애물로 감지 거리 정하기 (낮은 장애물 감지 여부도 확인)
4. `04_Color_Calibrate` → 실제 신호등 타일 + 장착 높이에서 기준값 확인, 포화 여부 확인
5. `06_MBlockStyle_Decision` → 통합 판단 로직 확인 → 그다음 mBlock 연동 (`extras/mblock/BLOCKS.md`)

## 다른 파트와 맞춰야 할 것

- **핀맵(4번·하드웨어팀)**: 센서는 A0~A5만 쓰도록 제안해서 D핀은 모터·서보에 전부 양보.
  - `Servo` 라이브러리는 Timer1을 써서 **D9·D10 PWM이 꺼짐** → 모터 PWM은 D5·D6(또는 D3·D11) 권장
  - `tone()`을 쓰면 D3·D11 PWM이 꺼짐
  - A4·A5는 컬러센서(I2C) 전용
- **mBlock 연동 방식(1번·3번·4번)**: 모터·서보도 같은 패턴(헤더 전용 + int만 쓰는 간단 함수 파일)으로 만들면 mBlock에 넣는 방법이 하나로 통일됨. 함수 접두어 제안: 센서 `zs_`, 모터 `zm_`, 서보 `zsv_`
