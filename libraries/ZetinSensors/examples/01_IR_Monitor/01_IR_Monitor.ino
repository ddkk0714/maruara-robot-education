/*
 * 01_IR_Monitor — IR 센서 값 관찰
 * 시리얼 모니터(9600)에서 왼쪽/오른쪽 값, 검은색 판별, 라인 상태를 0.1초마다 출력
 * → 2회차 "검은색·흰색 바닥에서 센서 아날로그값 관찰" 시연용 / 배선 확인용
 */
#include <ZetinSensors.h>

ZLineSensor line;   // 기본 핀: A0(왼쪽), A1(오른쪽)

const char *stateName(ZLineSensor::State s) {
  switch (s) {
    case ZLineSensor::ONLY_LEFT:  return "왼쪽만 선 → 왼쪽으로";
    case ZLineSensor::ONLY_RIGHT: return "오른쪽만 선 → 오른쪽으로";
    case ZLineSensor::BOTH:       return "둘 다 선 (교차/도착선?)";
    default:                      return "둘 다 흰색";
  }
}

void setup() {
  Serial.begin(9600);
  line.begin();
  line.setThreshold(500);   // 02_IR_Calibrate 결과로 바꾸기
  Serial.println(F("L값\tR값\tL검정\tR검정\t상태"));
}

void loop() {
  int l = line.readLeft();
  int r = line.readRight();
  ZLineSensor::State s = line.state();
  Serial.print(l); Serial.print('\t');
  Serial.print(r); Serial.print('\t');
  Serial.print((s & 1) ? "O" : "-"); Serial.print('\t');
  Serial.print((s & 2) ? "O" : "-"); Serial.print('\t');
  Serial.println(stateName(s));
  delay(100);
}
