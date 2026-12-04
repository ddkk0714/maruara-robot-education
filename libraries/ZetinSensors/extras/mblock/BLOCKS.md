# 학생용 센서 블록 설계 + mBlock 연동

대상: 초2~6 (노션 기준). 원칙:
- 핀 번호·I2C·PWM 같은 하드웨어 개념은 블록에 **노출하지 않음**
- 입력은 드롭다운(왼쪽/오른쪽, 빨강/초록)과 숫자 하나 정도로 단순하게
- 값 블록은 0~1023(IR), cm(초음파), %(컬러)처럼 **관찰하고 비교할 수 있는 숫자**만 반환
- "검은 선 위인가?", "장애물이 있나?" 같은 **참/거짓 블록**을 둬서 낮은 학년은 숫자 비교 없이도 조건문을 만들 수 있게

## 1. 블록 목록

종류: ⬭ 값(reporter) / ⬡ 참·거짓(boolean) / ▭ 명령(command)

### IR 센서 (2회차)
| 블록 문구 (안) | 종류 | 생성 코드 (Upload transcode `code`) | 단계 |
|---|---|---|---|
| `[왼쪽▼] IR 센서 값` | ⬭ | `zs_irValue(/*{side}*/)` | 기본 |
| `[왼쪽▼] 센서가 검은 선 위에 있나?` | ⬡ | `zs_irIsBlack(/*{side}*/)` | 기본 |
| `IR 기준값을 (500) 으로 정하기` | ▭ | `zs_irSetThreshold(/*{value}*/);` | 기본 |
| `라인을 마지막으로 본 쪽이 [왼쪽▼] 인가?` | ⬡ | `(zs_lineLastSeen() == /*{lastside}*/)` | 3회차 회피 복귀용 |

드롭다운 값: `side` 왼쪽=0 / 오른쪽=1, `lastside` 왼쪽=1 / 오른쪽=2

### 초음파 센서 (3회차)
| 블록 문구 (안) | 종류 | 생성 코드 | 단계 |
|---|---|---|---|
| `앞 물체까지 거리(cm)` | ⬭ | `zs_distanceCm()` | 기본 |
| `앞 (15) cm 안에 장애물이 있나?` | ⬡ | `zs_obstacleWithin(/*{cm}*/)` | 기본 |

> 물체가 없으면 거리 블록은 **100**을 돌려줌 (0이 아님). 학생에게 "100 = 아무것도 없음"으로 설명.

### 컬러 센서 (4회차)
| 블록 문구 (안) | 종류 | 생성 코드 | 단계 |
|---|---|---|---|
| `바닥 색이 [빨강▼] 인가?` | ⬡ | `zs_colorIs(/*{color}*/)` | 기본 |
| `컬러센서 [빨강▼] 비율(%)` | ⬭ | `zs_colorPercent(/*{color}*/)` | 기본 |
| `[빨강▼] 판별 기준을 (45) % 로 정하기` | ▭ | `zs_colorSetThreshold(/*{color}*/, /*{percent}*/);` | 심화 |
| `컬러센서 밝기` | ⬭ | `zs_colorBrightness()` | 멘토용 |

드롭다운 값: `color` 빨강=1 / 초록=2

### 공통 Upload transcode 설정 (모든 블록 동일)
- `include` : `"src/ZetinSensorsMB.h"` (업로드한 파일 목록에서 선택. `<Wire.h>`는 mBlock Uno 템플릿이 자동으로 넣어줌 — 확인됨)
- `declare` / `setup` / `loop` : **비워둠** (함수가 처음 불릴 때 센서를 자동 초기화하므로 필요 없음)
- ⚠️ **파라미터는 반드시 `/*{이름}*/` 형식**. `{side}`처럼 쓰면 치환되지 않고 그대로 코드에 들어가 컴파일 에러남 (실제로 겪음)

## 0. 실제 검증 결과 (2026-11-27, 확장 `ZETIN Sensors` ext_96a2ec49)

| 항목 | 결과 |
|---|---|
| `.h` 6개를 Extension Builder 소스 파일로 업로드 | ✅ `src/…h`로 등록, 확장 JS에 같이 패키징됨 |
| 한국어 블록 문구·드롭다운(왼쪽/오른쪽, 빨강/초록) | ✅ mBlock 블록 목록에 그대로 표시 |
| 참/거짓·숫자 블록 모양 | ✅ 조건 칸·값 칸에 정상 결합 |
| 드롭다운 값 치환 | ✅ `오른쪽`→`zs_irIsBlack(1)`, `초록`→`zs_colorIs(2)` (`/*{…}*/` 사용 시) |
| 생성 코드 그대로 UNO 컴파일 | ✅ avr-gcc로 확인: 전체 예시 7.4KB flash / 487B RAM, 경고는 mBlock `_delay` 템플릿 1건뿐 |
| 지원 장치 | `arduino_uno`만 남김 (전부 두면 미리보기 로딩이 매우 느림) |
| 실제 UNO 업로드·실행 | ❌ 미확인 — PC mBlock 앱 연결 오류("configuration environment"), 브라우저 Web Serial은 이 환경에서 포트 선택 불가 |

**알아둘 점**
- mBlock 시리얼 블록을 쓰면 `Serial.begin(115200)`이 자동으로 들어감 → 값 관찰 시 시리얼 모니터 **115200**
- 블록 수정 후 Preview를 다시 눌러도 브라우저가 예전 확장 파일을 캐시해서 쓸 수 있음 → 새로고침(강력 새로고침) 필요

## 2. 학생 예시 (블록 → 생성 코드)

2회차 라인트레이싱 (센서가 선을 사이에 두는 배치 가정)
```
무한 반복
  만약 <[왼쪽] 센서가 검은 선 위에 있나?> 라면  → 왼쪽으로 회전   (모터 블록: 3번)
  아니면 만약 <[오른쪽] 센서가 검은 선 위에 있나?> 라면 → 오른쪽으로 회전
  아니면 → 직진
```
```cpp
while(1) {
  if (zs_irIsBlack(0)) { /* 왼쪽 회전 */ }
  else if (zs_irIsBlack(1)) { /* 오른쪽 회전 */ }
  else { /* 직진 */ }
  _loop();
}
```
4회차 통합: `examples/06_MBlockStyle_Decision` 참고 (신호등 > 장애물 > 라인 순서)

## 3. mBlock 연동 절차 (Extension Builder)

1. https://ext.mblock.cc 로그인 → 새 extension, `Support device/sprite` = **arduino_uno**
2. `Transcode settings` 탭 → `Source file` **+** → `src/` 의 `.h` 6개 전부 업로드
   (`ZetinSensorsMB.h`, `ZetinSensors.h`, `ZetinPins.h`, `ZLineSensor.h`, `ZUltrasonic.h`, `ZColorSensor.h`)
   → `src/ZetinSensorsMB.h` 처럼 표시되면 정상. 파일끼리 `"ZetinSensors.h"`처럼 같은 폴더 기준으로 include하므로 **폴더 구조 없이 평평하게** 올리면 됨
3. `Transcoding language support` = **Arduino C**
4. `Block settings`에서 블록 추가 → `Upload transcode` 탭에 위 표의 `include` / `code` 입력
5. 저장 → `.mext` 다운로드 → mBlock 5 PC에 드래그 → Arduino Uno 장치에 `+ extension`으로 추가
6. **Upload 모드**로 업로드 (Live 모드는 지원 안 함)

## 4. 검증 체크리스트 (블록 하나씩 순서대로)

시리얼 출력 없이 확인하려면 **D13 내장 LED**를 쓰면 편함: `만약 <조건> 이면 디지털 13번 HIGH 아니면 LOW`

| # | 확인 내용 | 결과 |
|---|---|---|
| 0 | Arduino IDE에서 `05_SensorCheck_All` 전부 PASS (실물 배선 OK 확인) | ☐ |
| 1 | IR 블록 1개만 넣은 확장 → 컴파일·업로드 성공 | ☐ |
| 2 | `<[왼쪽] 센서가 검은 선 위에 있나?>`로 LED 켜짐/꺼짐 | ☐ |
| 3 | `<앞 (15)cm 안에 장애물?>`로 LED 동작 | ☐ |
| 4 | **컬러 블록 추가 후 컴파일** (Wire 라이브러리 연결이 가장 큰 위험 지점) | ☐ |
| 5 | `<바닥 색이 [빨강]?>`로 LED 동작 | ☐ |
| 6 | 블록 3종 + 모터 블록(3번) 함께 업로드 → USB 빼고 배터리로 동작 | ☐ |
| 7 | 학생 예시 프로그램(2회차 라인트레이싱) 블록으로 재현 | ☐ |

## 5. 위험요소와 대응

| # | 위험 | 증상 | 대응 |
|---|---|---|---|
| ① | mBlock 빌더가 `Wire` 라이브러리를 못 찾음 | `Wire.h: No such file` 또는 `undefined reference to Wire` | include에 `<Wire.h>` 추가 (메인 스케치에서 include해야 빌더가 라이브러리를 연결하는 경우가 있음) |
| ② | mBlock 내장 Arduino 코어가 구버전 | `setWireTimeout` 관련 에러 | 이미 `#if defined(WIRE_HAS_TIMEOUT)`로 막아둠 → 발생하지 않아야 정상 |
| ③ | 같은 include가 블록마다 반복 | 중복 정의 에러 | 모든 헤더가 `#pragma once` + 객체가 MB 헤더에만 있음 → 발생하지 않아야 정상 |
| ④ | mBlock 변수(실수형)를 함수에 넣음 | — | int로 자동 변환됨 (`mb_sim` 테스트에서 확인) |
| ⑤ | mBlock 자체가 안 맞음 | 위 대응으로도 실패 | **블록 정의만 다시 만들면 됨** — `zs_*` 함수는 그대로라 PictoBlox 등으로 옮겨도 C 코드는 재사용 |
