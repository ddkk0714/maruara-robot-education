/*
 * 05_SensorCheck_All — 로봇 1대 센서 일괄 점검 (PASS / FAIL)
 * 로봇 10대 양산 후, 매 수업 전, 5회차 대회 전 점검용
 * 업로드 후 시리얼 모니터(9600) 확인. 아무 키나 입력하면 다시 점검.
 *
 * 점검 기준
 *  - IR : 값이 0~5 또는 1018~1023에 붙어 있으면 FAIL (선 빠짐/단락 의심)
 *  - 초음파 : 5초 안에 에코가 한 번이라도 돌아오면 PASS (앞이 1m 넘게 비면 손을 대기)
 *  - 컬러 : I2C 응답 + 측정값이 0이 아니면 PASS
 */
#include <ZetinSensors.h>

ZLineSensor line;
ZUltrasonic sonar;
ZColorSensor color;

void printResult(const __FlashStringHelper *name, bool ok, const __FlashStringHelper *hint) {
  Serial.print(ok ? F("[PASS] ") : F("[FAIL] "));
  Serial.print(name);
  if (!ok) { Serial.print(F("  → ")); Serial.print(hint); }
  Serial.println();
}

bool checkIR(uint8_t side) {
  int v = line.readRaw(side);
  Serial.print(side ? F("  IR 오른쪽 값=") : F("  IR 왼쪽 값=")); Serial.println(v);
  return v > 5 && v < 1018;
}

// 초음파: 에코가 한 번이라도 돌아오면(최대거리 미만) 배선 정상으로 판단.
// 앞이 1m 넘게 비어 있으면 에코가 없을 수 있으니, 그때만 손을 대라고 안내.
bool checkSonar() {
  Serial.println(F("  초음파: 측정 중... (앞이 비어 있으면 손을 50cm 안에 대세요, 5초)"));
  unsigned long t = millis();
  while (millis() - t < 5000) {
    int d = sonar.readCm();
    if (d < sonar.maxDistance()) { Serial.print(F("  측정 거리=")); Serial.print(d); Serial.println(F("cm")); return true; }
    delay(30);
  }
  return false;
}

bool checkColor() {
  unsigned long t = millis();
  while (millis() - t < 300) { if (color.update()) break; }
  if (!color.isConnected()) return false;
  Serial.print(F("  컬러 ID=0x")); Serial.print(color.chipId(), HEX);
  Serial.print(F(" 밝기=")); Serial.println(color.clear());
  return color.clear() > 0;
}

void runCheck() {
  Serial.println(F("\n===== 센서 점검 시작 ====="));
  printResult(F("IR 왼쪽(A0)"),  checkIR(0), F("배선/전원 확인, 센서가 바닥을 향하는지"));
  printResult(F("IR 오른쪽(A1)"), checkIR(1), F("배선/전원 확인, 센서가 바닥을 향하는지"));
  printResult(F("초음파(D2/D4)"), checkSonar(), F("TRIG/ECHO 바뀜, VCC/GND 확인"));
  printResult(F("컬러(I2C A4/A5)"), checkColor(), F("SDA/SCL 바뀜, VIN/GND 확인"));
  Serial.println(F("===== 끝 (다시 하려면 아무 키 입력) ====="));
}

void setup() {
  Serial.begin(9600);
  line.begin();
  sonar.begin();
  color.begin();
  delay(100);
  runCheck();
}

void loop() {
  if (Serial.available()) {
    while (Serial.available()) Serial.read();
    runCheck();
  }
}
