/*
 * 04_Color_Calibrate — 컬러센서 값 관찰 + 판별 기준 찾기
 * 평소: 0.2초마다 R/G/B 원시값, 비율(%), 밝기, 판별 결과 출력
 * 기준값 찾기 (센서를 실제 장착 높이로 대고):
 *   f : 바닥(라인 옆 흰 바닥) 측정
 *   r : 빨간 타일 측정
 *   g : 초록 타일 측정
 *   → 세 개 다 측정하면 추천 기준값 출력
 */
#include <ZetinSensors.h>

ZColorSensor color;
int fR = -1, fG = -1, rR = -1, gG = -1;
uint16_t fC = 0;

const char *name(ZColorSensor::Color c) {
  switch (c) {
    case ZColorSensor::RED:   return "빨강";
    case ZColorSensor::GREEN: return "초록";
    case ZColorSensor::BLUE:  return "파랑";
    default:                  return "없음";
  }
}

void measure(int &pr, int &pg, uint16_t &cl) {   // 약 0.5초 평균
  long sr = 0, sg = 0, sc = 0; int n = 0;
  unsigned long t = millis();
  while (millis() - t < 500) {
    if (color.update()) { sr += color.redPercent(); sg += color.greenPercent(); sc += color.clear(); n++; }
  }
  if (n == 0) { pr = pg = 0; cl = 0; return; }
  pr = sr / n; pg = sg / n; cl = sc / n;
}

void setup() {
  Serial.begin(9600);
  if (color.begin(24, ZColorSensor::GAIN_4X)) {
    Serial.print(F("컬러센서 연결됨, ID=0x")); Serial.println(color.chipId(), HEX);
  } else {
    Serial.println(F("[경고] 컬러센서 응답 없음 — SDA=A4, SCL=A5, VIN, GND 확인 (연결되면 자동 재시도)"));
  }
  Serial.println(F("R\tG\tB\tR%\tG%\tB%\t밝기\t판별(즉시/확정)"));
}

void loop() {
  if (Serial.available()) {
    char c = Serial.read();
    int pr, pg; uint16_t cl;
    if (c == 'f') { measure(pr, pg, cl); fR = pr; fG = pg; fC = cl;
      Serial.print(F("바닥: R%=")); Serial.print(pr); Serial.print(F(" G%=")); Serial.print(pg); Serial.print(F(" 밝기=")); Serial.println(cl); }
    if (c == 'r') { measure(pr, pg, cl); rR = pr;
      Serial.print(F("빨간 타일: R%=")); Serial.print(pr); Serial.print(F(" 밝기=")); Serial.println(cl); }
    if (c == 'g') { measure(pr, pg, cl); gG = pg;
      Serial.print(F("초록 타일: G%=")); Serial.print(pg); Serial.print(F(" 밝기=")); Serial.println(cl); }
    if (fR >= 0 && rR >= 0 && gG >= 0) {
      Serial.println(F("--- 추천 기준값 (바닥과 타일의 중간) ---"));
      Serial.print(F("setColorThreshold(RED, "));   Serial.print((fR + rR) / 2); Serial.println(F(");"));
      Serial.print(F("setColorThreshold(GREEN, ")); Serial.print((fG + gG) / 2); Serial.println(F(");"));
      if (rR - fR < 10) Serial.println(F("[주의] 빨강이 바닥과 비슷합니다. 타일 색/센서 높이 확인"));
      if (gG - fG < 10) Serial.println(F("[주의] 초록이 바닥과 비슷합니다. 타일 색/센서 높이 확인"));
      Serial.print(F("참고: 바닥 밝기 ")); Serial.print(fC);
      Serial.println(F(" — 들렸을 때 NONE 처리하려면 setMinBrightness()로 이보다 충분히 낮게"));
    }
  }

  static unsigned long last = 0;
  if (millis() - last < 200) return;
  last = millis();
  if (!color.isConnected()) { color.update(); Serial.println(F("(컬러센서 미연결)")); return; }
  Serial.print(color.red());   Serial.print('\t');
  Serial.print(color.green()); Serial.print('\t');
  Serial.print(color.blue());  Serial.print('\t');
  Serial.print(color.redPercent());   Serial.print('\t');
  Serial.print(color.greenPercent()); Serial.print('\t');
  Serial.print(color.bluePercent());  Serial.print('\t');
  Serial.print(color.clear());
  if (color.saturated()) Serial.print(F("(포화!)"));
  Serial.print('\t');
  Serial.print(name(color.rawColor())); Serial.print('/');
  Serial.println(name(color.color()));
}
