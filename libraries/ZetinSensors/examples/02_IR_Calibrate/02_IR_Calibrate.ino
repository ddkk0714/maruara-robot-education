/*
 * 02_IR_Calibrate — IR 센서 기준값 찾기
 * 1) 두 센서를 흰 바닥 위에 두고 시리얼 모니터에 w 입력 + Enter
 * 2) 두 센서를 검은 선 위에 두고 b 입력 + Enter
 * → 추천 기준값과 극성(검은색이 큰 값인지)을 출력
 *
 * 로봇마다 센서 높이·모듈 편차가 있어 10대 모두 한 번씩 확인 권장
 * (결과 값이 비슷하면 모든 로봇에 같은 기준값을 써도 됨)
 */
#include <ZetinSensors.h>

ZLineSensor line;
int wL = -1, wR = -1, bL = -1, bR = -1;

int avg(uint8_t side) {           // 0.3초 동안 평균
  long sum = 0;
  for (int i = 0; i < 30; i++) { sum += line.readRaw(side); delay(10); }
  return (int)(sum / 30);
}

void setup() {
  Serial.begin(9600);
  line.begin();
  Serial.println(F("흰 바닥 위: w  /  검은 선 위: b  입력"));
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'w') {
    wL = avg(0); wR = avg(1);
    Serial.print(F("흰색  L=")); Serial.print(wL); Serial.print(F(" R=")); Serial.println(wR);
  } else if (c == 'b') {
    bL = avg(0); bR = avg(1);
    Serial.print(F("검은색 L=")); Serial.print(bL); Serial.print(F(" R=")); Serial.println(bR);
  } else {
    return;
  }
  if (wL < 0 || bL < 0) return;

  if (line.calibrate(wL, wR, bL, bR)) {
    Serial.println(F("--- 결과 ---"));
    Serial.print(F("검은색이 큰 값? ")); Serial.println(line.blackIsHigh() ? F("예 (setBlackIsHigh(true))") : F("아니오 (setBlackIsHigh(false))"));
    Serial.print(F("기준값 L=")); Serial.print(line.threshold(0));
    Serial.print(F("  R=")); Serial.println(line.threshold(1));
    Serial.print(F("→ 공통 기준값 추천: ")); Serial.println((line.threshold(0) + line.threshold(1)) / 2);
  } else {
    Serial.println(F("[실패] 흰색/검은색 차이가 너무 작거나 두 센서 방향이 다릅니다."));
    Serial.println(F("       센서 높이(바닥에서 약 5~10mm), 배선, 라인 테이프를 확인하세요."));
  }
}
