/*
 * ZR_SonarLive — 초음파 실시간 확인 (115200)
 * 0.2초마다: 에코 길이(us), 거리(cm), 최근 1초 동안 반사 없음 횟수
 * 바퀴·팔은 움직이지 않는다 (모터는 정지 상태로 고정).
 */
#include <ZetinRobot.h>

unsigned long echoUs() {
  digitalWrite(ZR_PIN_US_TRIG, LOW);  delayMicroseconds(2);
  digitalWrite(ZR_PIN_US_TRIG, HIGH); delayMicroseconds(10);
  digitalWrite(ZR_PIN_US_TRIG, LOW);
  return pulseIn(ZR_PIN_US_ECHO, HIGH, 30000UL);   // 최대 30ms (약 5m)
}

void setup() {
  Serial.begin(115200);
  zr_begin();
  zr_stop();
  Serial.println(F("### SonarLive  us / cm / ECHO핀 지금 상태"));
}

void loop() {
  int echoIdle = digitalRead(ZR_PIN_US_ECHO);   // 재기 전 ECHO 핀 (정상은 0)
  unsigned long us = echoUs();
  Serial.print(F("echo=")); Serial.print(us);
  Serial.print(F("us  거리="));
  if (us == 0) Serial.print(F("반사없음"));
  else { Serial.print(us / 58); Serial.print(F("cm")); }
  Serial.print(F("  재기전ECHO=")); Serial.println(echoIdle);
  delay(200);
}
