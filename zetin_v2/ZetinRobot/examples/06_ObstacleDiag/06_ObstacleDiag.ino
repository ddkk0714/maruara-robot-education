/*
 * ZR_ObstacleDiag — "달리다 감지 → 정지 → 팔"이 되다 안 되다 하는 원인 찾기 (v2 ZetinRobot 기준)
 * 시리얼 모니터 115200.
 * 1단계 (손 신호 후): 로봇을 세워 두고 앞 15cm쯤에 물건 → 거리 40번 (반사 없음 횟수, 흔들림)
 * 2단계 (자동): 바퀴 정지 상태에서 팔만 3번 → 그동안 5V 최저값
 * 3단계 (손 신호마다 반복): 물건에서 50cm쯤 떨어진 곳에서 30%로 직진 → 15cm 감지하면 정지 → 팔
 *        매 측정 줄: t(ms), 필터 거리, 원래 거리, 5V(mV) / 끝에 요약
 * 리셋되면 "### BOOT"가 다시 찍힌다 (리셋 = 전압 떨어짐 의심).
 */
#include <ZetinRobot.h>

const int DRIVE_PCT = 30;
const int STOP_CM = 15;

long readVccMv() {               // AVcc(=5V 선)를 내부 1.1V 기준으로 잰다
  uint8_t old = ADMUX;
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
  delayMicroseconds(300);
  ADCSRA |= _BV(ADSC); while (ADCSRA & _BV(ADSC)) {}
  uint16_t v = ADC;
  ADMUX = old;
  return v ? 1125300L / v : 0;   // 1.1V*1023*1000
}

void armMoveLogged(int angle, long &minMv) {
  zr_servoWrite(angle);
  unsigned long t0 = millis();
  while (millis() - t0 < 700) { long v = readVccMv(); if (v < minMv) minMv = v; }
}

void setup() {
  Serial.begin(115200);
  zr_begin();
  Serial.println();
  Serial.print(F("### BOOT  t=")); Serial.print(millis());
  Serial.print(F("ms  Vcc=")); Serial.print(readVccMv()); Serial.println(F("mV"));
  zr_setArm(90, 170);

#if 0  // 1·2단계는 건너뜀 (주행 테스트만)
  Serial.println(F("[1] 로봇 세우고 앞 15cm에 물건. 손을 초음파 5cm 안에 대면 시작"));
  zr_waitStart(ZR_START_HAND, 2);
  int noEcho = 0, mn = 999, mx = 0;
  for (int i = 0; i < 40; i++) {
    int raw = zr_distanceRaw();
    if (raw >= ZR_US_MAX_CM) noEcho++;
    if (raw < mn) mn = raw;
    if (raw > mx) mx = raw;
    Serial.print(F("S1 ")); Serial.print(i); Serial.print(' '); Serial.println(raw);
    delay(30);
  }
  Serial.print(F("[1] 결과 반사없음=")); Serial.print(noEcho);
  Serial.print(F("/40 최소=")); Serial.print(mn); Serial.print(F(" 최대=")); Serial.println(mx);

  Serial.println(F("[2] 팔만 3번 (바퀴 정지)"));
  for (int k = 0; k < 3; k++) {
    long minMv = 99999;
    armMoveLogged(170, minMv); armMoveLogged(90, minMv);
    Serial.print(F("[2] ")); Serial.print(k + 1); Serial.print(F("번째 팔 동작 중 5V 최저="));
    Serial.print(minMv); Serial.println(F("mV"));
  }
#endif
  Serial.println(F("거리 필터 수정판 (0.1초 넘은 값 버림)"));
}

int run = 0;
void loop() {
  run++;
  Serial.print(F("[3] 주행 ")); Serial.print(run);
  Serial.println(F(": 물건에서 50cm 떨어뜨려 놓고 손 신호 → 2초 뒤 출발"));
  zr_waitStart(ZR_START_HAND, 2);
  zr_drive(ZR_FORWARD, DRIVE_PCT);
  unsigned long t0 = millis();
  int noEcho = 0, n = 0, minSeen = 999, streak = 0, maxStreak = 0;
  long minMv = 99999;
  bool hit = false;
  while (millis() - t0 < 6000) {
    int f = zr_distance();
    int raw = zr_sonar().buf[(zr_sonar().idx + 2) % 3];
    long mv = readVccMv(); if (mv < minMv) minMv = mv;
    n++;
    if (raw >= ZR_US_MAX_CM) { noEcho++; streak++; if (streak > maxStreak) maxStreak = streak; } else streak = 0;
    if (raw < minSeen) minSeen = raw;
    Serial.print(millis() - t0); Serial.print(' '); Serial.print(f); Serial.print(' ');
    Serial.print(raw); Serial.print(' '); Serial.println(mv);
    if (f < ZR_US_MAX_CM && f <= STOP_CM) { hit = true; break; }
  }
  unsigned long tHit = millis() - t0;
  zr_stop();
  delay(400);
  int after = zr_distanceRaw();
  long armMin = 99999;
  if (hit) { delay(100); armMoveLogged(170, armMin); armMoveLogged(90, armMin); }
  Serial.print(F("[3] 결과 ")); Serial.print(hit ? F("감지O ") : F("감지X(6초) "));
  Serial.print(F("감지시각=")); Serial.print(tHit);
  Serial.print(F("ms 멈춘뒤거리=")); Serial.print(after);
  Serial.print(F("cm 본최소=")); Serial.print(minSeen);
  Serial.print(F(" 반사없음=")); Serial.print(noEcho); Serial.print('/'); Serial.print(n);
  Serial.print(F(" 연속최대=")); Serial.print(maxStreak);
  Serial.print(F(" 주행5V최저=")); Serial.print(minMv);
  Serial.print(F(" 팔5V최저=")); Serial.println(hit ? armMin : 0);
}
