/*
 * ZetinRobot.h — 마루아라 ZETIN 로봇 라이브러리 v2 (헤더 파일 하나)
 * ------------------------------------------------------------------
 * mBlock 확장 "ZETIN 로봇"(ZETIN_Robot.mext)과 Arduino IDE 예제가 같은 이 파일을 쓴다.
 *
 * v1(확장 5개)에서 겪은 문제를 피하려고 이렇게 만들었다.
 *  - 파일이 하나뿐이고 .cpp가 없다.
 *    v1: 같은 헤더를 확장 5개가 각자 품어서 버전이 섞이면 컴파일이 깨졌다.
 *    v1: Servo.cpp가 확장 3개에 들어가 3번 링크되었다(multiple definition).
 *  - 서보는 Servo 라이브러리 없이 Timer1 하드웨어 PWM으로 D9를 직접 제어한다.
 *    (mBlock libmbot.a 안의 Servo와 겹칠 일이 없다. 대신 D10 analogWrite는 못 쓴다.)
 *  - 모터 좌우·방향은 다시 빌드하지 않고 설정 블록(zr_setWheels)으로 바꾼다.
 *    v1: 바퀴를 띄운 채 테스트하다가 IR이 흰 바닥을 검은색으로 읽어 좌우를 잘못 판단했다.
 *  - 왼쪽·오른쪽 PWM 주파수를 맞춘다 (D3 Timer2를 약 980Hz로, D5 Timer0과 같게).
 *  - 직진 맞추기(좌우 속도 %)를 모든 주행에 적용한다.
 *  - 기다리는 동작에는 모두 최대 시간이 있다. (12/4 회의)
 *  - 팔(서보)을 움직이기 전에 항상 바퀴를 먼저 세운다. (12/4 회의)
 *
 * 핀맵 (하드웨어팀 2026-11-28. 스케치에서 #include 전에 #define 하면 바꿀 수 있다)
 *   TB6612  A채널 AIN1=D7 AIN2=D8 PWMA=D3 / B채널 BIN1=D11 BIN2=D12 PWMB=D5 / STBY=D6
 *   IR      왼쪽=A0 오른쪽=A1 (아날로그, 검은색일수록 값이 큼)
 *   초음파  TRIG=D2 ECHO=D4
 *   컬러    TCS34725 I2C (SDA=A4 SCL=A5, 주소 0x29)
 *   서보    D9
 *
 * 실측값 (12/20, 로봇 1대, 실제 높이)
 *   IR 흰 바닥 약 22, 검은 테이프 약 150(왼쪽)~270(오른쪽) → 기준 90
 */
#ifndef ZETIN_ROBOT_H
#define ZETIN_ROBOT_H

#include <Arduino.h>
#include <Wire.h>

#define ZETIN_ROBOT_VERSION "2.1.1"

// ======================= 핀 =======================
#ifndef ZR_PIN_A_IN1
#define ZR_PIN_A_IN1 7
#endif
#ifndef ZR_PIN_A_IN2
#define ZR_PIN_A_IN2 8
#endif
#ifndef ZR_PIN_A_PWM
#define ZR_PIN_A_PWM 3
#endif
#ifndef ZR_PIN_B_IN1
#define ZR_PIN_B_IN1 11
#endif
#ifndef ZR_PIN_B_IN2
#define ZR_PIN_B_IN2 12
#endif
#ifndef ZR_PIN_B_PWM
#define ZR_PIN_B_PWM 5
#endif
#ifndef ZR_PIN_STBY
#define ZR_PIN_STBY 6
#endif
#ifndef ZR_PIN_IR_LEFT
#define ZR_PIN_IR_LEFT A0
#endif
#ifndef ZR_PIN_IR_RIGHT
#define ZR_PIN_IR_RIGHT A1
#endif
#ifndef ZR_PIN_US_TRIG
#define ZR_PIN_US_TRIG 2
#endif
#ifndef ZR_PIN_US_ECHO
#define ZR_PIN_US_ECHO 4
#endif
#ifndef ZR_COLOR_ADDR
#define ZR_COLOR_ADDR 0x29
#endif
// 서보는 Timer1 OC1A(D9)를 쓴다. 다른 핀으로 바꿀 수 없다.

// ======================= 기본값 =======================
#ifndef ZR_IR_THRESHOLD
#define ZR_IR_THRESHOLD 90       // 12/20 실측: 흰 22, 검은 150~270
#endif
#ifndef ZR_IR_HYSTERESIS
#define ZR_IR_HYSTERESIS 10      // 기준값 근처 깜빡임 방지
#endif
#ifndef ZR_US_MAX_CM
#define ZR_US_MAX_CM 100         // 이보다 멀면 "없음". 짧을수록 측정이 빨리 끝남
#endif
#ifndef ZR_SERVO_MIN_US
#define ZR_SERVO_MIN_US 500      // 0도 펄스 폭
#endif
#ifndef ZR_SERVO_MAX_US
#define ZR_SERVO_MAX_US 2500     // 180도 펄스 폭
#endif
#ifndef ZR_MATCH_PWM_FREQ
#define ZR_MATCH_PWM_FREQ 1      // 1: D3(Timer2)을 약 980Hz로 올려 D5(Timer0)와 맞춤
#endif

// 메뉴 값
#define ZR_LEFT   0
#define ZR_RIGHT  1

#define ZR_FORWARD   0
#define ZR_BACKWARD  1
#define ZR_SPIN_LEFT  2
#define ZR_SPIN_RIGHT 3

#define ZR_GO         0
#define ZR_TURN_LEFT  1
#define ZR_TURN_RIGHT 2
#define ZR_STOP       3

#define ZR_NONE  0
#define ZR_RED   1
#define ZR_GREEN 2
#define ZR_BLUE  3

#define ZR_ARM_HOME  0
#define ZR_ARM_SWEEP 1

#define ZR_START_HAND  0
#define ZR_START_COLOR 1

// ======================= 공통 =======================
inline int zr_clamp(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline void zr_waitMs(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) {}
}

inline unsigned long zr_secToMs(float sec, float maxSec) {
  if (!(sec > 0)) return 0;
  if (sec > maxSec) sec = maxSec;
  return (unsigned long)(sec * 1000.0f);
}

// 설정값 모음 (설정 블록으로 바꾼다)
struct ZrConfig {
  // 바퀴
  bool swapWheels = false;   // true: B채널이 왼쪽 바퀴
  bool invertLeft = false;   // true: 왼쪽 바퀴 앞/뒤 반대
  bool invertRight = false;
  int trimLeft = 100;        // 직진 맞추기 % (50~100)
  int trimRight = 100;
  // 선 따라가기
  int goSpeed = 30;          // 앞으로 갈 때 %
  int turnSpeed = 10;        // 꺾을 때 안쪽 바퀴 % (바깥쪽은 goSpeed)
  // 부드럽게 따라가기 (비례 제어)
  int smoothBase = 30;       // 선이 가운데일 때 두 바퀴 %
  int smoothGain = 20;       // 한쪽 센서가 완전히 검은색일 때 더하고 빼는 %
  // 장애물
  int spinSpeed = 45;        // 피해 갈 때 도는 속도 %
  int pushSpeed = 30;        // 밀기·선 찾기 속도 %
  float turnSec = 0.4f;      // 피해 가기: 90도쯤 도는 시간
  float sideSec = 0.8f;      // 옆으로 비키는 시간
  float passSec = 1.2f;      // 물건 옆을 지나가는 시간
  float findSec = 3.0f;      // 선을 찾을 때 최대 시간
  // 팔
  int armHome = 90;          // 처음 각도
  int armSweep = 170;        // 치울 때 각도
  int armMoveMs = 700;       // 팔이 움직이는 데 기다리는 시간
  int armStepMs = 10;        // 팔이 1도 움직이는 데 쓰는 시간(ms). 클수록 천천히, 0이면 한 번에
};

inline ZrConfig& zr_cfg() {
  static ZrConfig c;
  return c;
}

// ======================= 모터 (TB6612) =======================
// 채널 하나를 -100~100%로 돌린다. 0이면 짧은 브레이크 없이 멈춤(coast 대신 PWM 0).
inline void zr_channel(uint8_t in1, uint8_t in2, uint8_t pwm, int pct) {
  pct = zr_clamp(pct, -100, 100);
  if (pct == 0) {
    analogWrite(pwm, 0);
    digitalWrite(in1, LOW);
    digitalWrite(in2, LOW);
    return;
  }
  bool fwd = pct > 0;
  int a = fwd ? pct : -pct;
  digitalWrite(in1, fwd ? HIGH : LOW);
  digitalWrite(in2, fwd ? LOW : HIGH);
  analogWrite(pwm, (int)(((long)a * 255 + 50) / 100));
}

inline bool& zr_moving() {
  static bool m = false;
  return m;
}

// 마지막으로 요청한 바퀴 % (보정 전). [바퀴 하나] 블록이 다른 쪽 값을 유지하는 데 쓴다.
inline int* zr_req() {
  static int v[2] = {0, 0};
  return v;
}

// 왼쪽·오른쪽 바퀴를 %로 돌린다 (-100~100). 모든 주행이 여기를 거친다.
// 바퀴 설정(좌우 바꾸기, 방향 뒤집기)과 직진 맞추기를 여기서 적용한다.
inline void zr_wheels(int leftPct, int rightPct) {
  ZrConfig& c = zr_cfg();
  leftPct = zr_clamp(leftPct, -100, 100);
  rightPct = zr_clamp(rightPct, -100, 100);
  zr_req()[0] = leftPct;
  zr_req()[1] = rightPct;
  int l = (int)((long)leftPct * c.trimLeft / 100);
  int r = (int)((long)rightPct * c.trimRight / 100);
  if (c.invertLeft) l = -l;
  if (c.invertRight) r = -r;
  int a = c.swapWheels ? r : l;   // A채널
  int b = c.swapWheels ? l : r;   // B채널
  zr_channel(ZR_PIN_A_IN1, ZR_PIN_A_IN2, ZR_PIN_A_PWM, a);
  zr_channel(ZR_PIN_B_IN1, ZR_PIN_B_IN2, ZR_PIN_B_PWM, b);
  zr_moving() = (l != 0 || r != 0);
}

inline void zr_stop() { zr_wheels(0, 0); }

// ======================= IR 센서 =======================
struct ZrLine {
  int th[2] = {ZR_IR_THRESHOLD, ZR_IR_THRESHOLD};
  int whiteVal[2] = {22, 22};  // 12/20 실측 (부드럽게 따라가기용)
  int blackVal[2] = {150, 270};
  bool black[2] = {false, false};
  bool blackIsHigh = true;
};

inline ZrLine& zr_line() {
  static ZrLine l;
  return l;
}

// IR 숫자 (0~1023, 4번 읽은 평균)
inline int zr_irValue(int side) {
  uint8_t pin = side == ZR_RIGHT ? ZR_PIN_IR_RIGHT : ZR_PIN_IR_LEFT;
  unsigned int sum = 0;
  for (uint8_t i = 0; i < 4; i++) sum += analogRead(pin);
  return (int)(sum / 4);
}

// 검은 선 위에 있는지 (기준값 ± 히스테리시스로 판단)
inline int zr_seesLine(int side) {
  ZrLine& L = zr_line();
  uint8_t s = side == ZR_RIGHT ? 1 : 0;
  int v = zr_irValue(s);
  int th = L.th[s];
  int on = L.black[s] ? th - ZR_IR_HYSTERESIS : th + ZR_IR_HYSTERESIS;
  bool blk = L.blackIsHigh ? (v > on) : (v < on);
  L.black[s] = blk;
  return blk ? 1 : 0;
}

inline void zr_setLineThreshold(int v) {
  zr_line().th[0] = zr_line().th[1] = zr_clamp(v, 0, 1023);
}

// 검은 정도 0~100: 흰 바닥 값이면 0, 검은 테이프 값이면 100. 그 사이는 비례.
// 센서가 선 가장자리에 걸리면 중간 값이 나온다 → 얼마나 벗어났는지 알 수 있다.
inline int zr_blackness(int side) {
  ZrLine& L = zr_line();
  uint8_t s = side == ZR_RIGHT ? 1 : 0;
  long v = zr_irValue(s);
  long w = L.whiteVal[s], b = L.blackVal[s];
  if (b == w) return 0;
  long p = (v - w) * 100L / (b - w);
  return (int)(p < 0 ? 0 : (p > 100 ? 100 : p));
}

// ⚙ IR 범위: 센서마다 흰 바닥 값과 검은 테이프 값 (03_IRCalibrate로 잰다)
inline void zr_setIrRange(int whiteL, int blackL, int whiteR, int blackR) {
  ZrLine& L = zr_line();
  L.whiteVal[0] = zr_clamp(whiteL, 0, 1023); L.blackVal[0] = zr_clamp(blackL, 0, 1023);
  L.whiteVal[1] = zr_clamp(whiteR, 0, 1023); L.blackVal[1] = zr_clamp(blackR, 0, 1023);
}

inline void zr_setLineThresholds(int left, int right) {
  zr_line().th[0] = zr_clamp(left, 0, 1023);
  zr_line().th[1] = zr_clamp(right, 0, 1023);
}

// ======================= 초음파 =======================
struct ZrSonar {
  unsigned long lastMs = 0;
  bool has = false;
  uint8_t idx = 0;
  int buf[3] = {ZR_US_MAX_CM, ZR_US_MAX_CM, ZR_US_MAX_CM};
  int filtered = ZR_US_MAX_CM;
};

inline ZrSonar& zr_sonar() {
  static ZrSonar s;
  return s;
}

inline int zr_median3(int a, int b, int c) {
  if (a > b) { int t = a; a = b; b = t; }
  if (b > c) { int t = b; b = c; c = t; }
  if (a > b) { int t = a; a = b; b = t; }
  return b;
}

// 한 번 재기. 반사가 없으면 ZR_US_MAX_CM (0을 돌려주면 장애물로 오해하므로)
inline int zr_distanceRaw() {
  digitalWrite(ZR_PIN_US_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(ZR_PIN_US_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(ZR_PIN_US_TRIG, LOW);
  unsigned long us = pulseIn(ZR_PIN_US_ECHO, HIGH, (unsigned long)(ZR_US_MAX_CM + 5) * 58UL + 2500UL);
  zr_sonar().lastMs = millis();
  if (us == 0) return ZR_US_MAX_CM;
  long cm = (long)(us / 58UL);
  return cm > ZR_US_MAX_CM ? ZR_US_MAX_CM : (int)cm;
}

// 앞 물건까지 거리(cm). 최근 3번의 중간값. 25ms 안에 다시 부르면 이전 값.
inline int zr_distance() {
  ZrSonar& s = zr_sonar();
  unsigned long age = millis() - s.lastMs;
  if (s.has && age < 25) return s.filtered;
  int v = zr_distanceRaw();
  // 마지막으로 잰 지 0.1초가 넘었으면 예전 값은 버린다.
  // (출발 신호의 손, 팔·피해 가기 동안의 값이 남아 출발하자마자 "물건 있음"이 되던 문제)
  if (!s.has || age > 100) { s.buf[0] = s.buf[1] = s.buf[2] = v; s.has = true; }
  else s.buf[s.idx] = v;
  s.idx = (s.idx + 1) % 3;
  s.filtered = zr_median3(s.buf[0], s.buf[1], s.buf[2]);
  return s.filtered;
}

// 앞 (cm) 안에 물건이 있는지
inline int zr_obstacleWithin(int cm) {
  int d = zr_distance();
  return (d < ZR_US_MAX_CM && d <= cm) ? 1 : 0;
}

// ======================= 컬러 센서 (TCS34725) =======================
// v1 ZColorSensor와 같은 판단: R+G+B 중 가장 큰 색의 비율이 기준 이상이면 그 색.
// 밝기(Clear)가 너무 낮으면 "없음". 같은 색이 2번 연속 나와야 확정.
struct ZrColor {
  bool ok = false;
  uint8_t id = 0;
  unsigned long lastSample = 0, lastRetry = 0;
  uint16_t c = 0, r = 0, g = 0, b = 0;
  uint8_t pr = 0, pg = 0, pb = 0;
  uint8_t th[4] = {100, 45, 42, 45};   // 없음, 빨강, 초록, 파랑 기준 %
  uint16_t minClear = 30;
  uint8_t candidate = ZR_NONE, count = 0, stable = ZR_NONE;
};

inline ZrColor& zr_color() {
  static ZrColor c;
  return c;
}

inline bool zr_colorWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(ZR_COLOR_ADDR);
  Wire.write((uint8_t)(0x80 | reg));
  Wire.write(val);
  return Wire.endTransmission() == 0;
}

inline bool zr_colorRead(uint8_t reg, uint8_t* buf, uint8_t n) {
  Wire.beginTransmission(ZR_COLOR_ADDR);
  Wire.write((uint8_t)(0xA0 | reg));
  if (Wire.endTransmission() != 0) return false;
  if (Wire.requestFrom((uint8_t)ZR_COLOR_ADDR, n) != n) return false;
  for (uint8_t i = 0; i < n; i++) buf[i] = (uint8_t)Wire.read();
  return true;
}

inline bool zr_colorConnect() {
  ZrColor& s = zr_color();
  s.ok = false;
  s.candidate = s.stable = ZR_NONE;
  s.count = 0;
  uint8_t id;
  if (!zr_colorRead(0x12, &id, 1)) return false;   // 응답 없음 = 미연결
  s.id = id;
  if (!zr_colorWrite(0x01, 0xF6)) return false;     // ATIME: 약 24ms
  if (!zr_colorWrite(0x0F, 0x01)) return false;     // 게인 4배
  if (!zr_colorWrite(0x00, 0x01)) return false;     // 전원 켜기
  delay(3);
  if (!zr_colorWrite(0x00, 0x03)) return false;     // 측정 시작
  s.lastSample = millis();
  s.ok = true;
  return true;
}

// 새 값이 준비됐으면 읽는다. 센서가 빠지면 1초마다 다시 연결한다.
inline void zr_colorUpdate() {
  ZrColor& s = zr_color();
  unsigned long now = millis();
  if (!s.ok) {
    if (now - s.lastRetry >= 1000) { s.lastRetry = now; zr_colorConnect(); }
    if (!s.ok) return;
  }
  if (now - s.lastSample < 24) return;
  uint8_t buf[9];
  if (!zr_colorRead(0x13, buf, 9)) {
    s.ok = false;
    s.lastRetry = now;
    s.candidate = s.stable = ZR_NONE;
    s.count = 0;
    return;
  }
  if (!(buf[0] & 0x01)) return;
  s.lastSample = now;
  s.c = (uint16_t)buf[1] | ((uint16_t)buf[2] << 8);
  s.r = (uint16_t)buf[3] | ((uint16_t)buf[4] << 8);
  s.g = (uint16_t)buf[5] | ((uint16_t)buf[6] << 8);
  s.b = (uint16_t)buf[7] | ((uint16_t)buf[8] << 8);
  uint32_t sum = (uint32_t)s.r + s.g + s.b;
  if (sum == 0) { s.pr = s.pg = s.pb = 0; }
  else {
    s.pr = (uint8_t)(((uint32_t)s.r * 100UL + sum / 2) / sum);
    s.pg = (uint8_t)(((uint32_t)s.g * 100UL + sum / 2) / sum);
    s.pb = (uint8_t)(((uint32_t)s.b * 100UL + sum / 2) / sum);
  }
  uint8_t now_c = ZR_NONE;
  if (s.c >= s.minClear) {
    uint8_t dom = ZR_RED, p = s.pr;
    if (s.pg > p) { dom = ZR_GREEN; p = s.pg; }
    if (s.pb > p) { dom = ZR_BLUE; p = s.pb; }
    if (p >= s.th[dom]) now_c = dom;
  }
  if (now_c == s.candidate) { if (s.count < 255) s.count++; }
  else { s.candidate = now_c; s.count = 1; }
  if (s.count >= 2) s.stable = s.candidate;
}

// 보이는 색: 0 없음, 1 빨강, 2 초록, 3 파랑
inline int zr_colorCode() {
  zr_colorUpdate();
  return zr_color().stable;
}

inline int zr_colorIs(int c) { return zr_colorCode() == c ? 1 : 0; }

// 색 판단 기준 % (빨강·초록·파랑). 34~100
inline void zr_setColorThreshold(int color, int pct) {
  if (color < ZR_RED || color > ZR_BLUE) return;
  zr_color().th[color] = (uint8_t)zr_clamp(pct, 34, 100);
}

// ======================= 서보 (D9, Timer1 하드웨어 PWM) =======================
inline bool& zr_servoOn() {
  static bool on = false;
  return on;
}

inline int& zr_servoAngle() {
  static int a = -1;
  return a;
}

// 펄스를 낸다. 처음 부를 때 Timer1을 50Hz PWM(모드 14, ICR1 TOP)으로 설정한다.
inline void zr_servoWrite(int angle) {
  angle = zr_clamp(angle, 0, 180);
#if defined(TCCR1A) && defined(ICR1)
  if (!zr_servoOn()) {
    pinMode(9, OUTPUT);
    TCCR1A = 0;
    TCCR1B = 0;
    TCNT1 = 0;
    ICR1 = 39999;                              // 16MHz / 8 / 40000 = 50Hz (20ms)
    TCCR1A = _BV(COM1A1) | _BV(WGM11);         // D9(OC1A) 비반전 PWM
    TCCR1B = _BV(WGM13) | _BV(WGM12) | _BV(CS11);
    zr_servoOn() = true;
  }
  long us = ZR_SERVO_MIN_US + (long)(ZR_SERVO_MAX_US - ZR_SERVO_MIN_US) * angle / 180;
  OCR1A = (uint16_t)(us * 2);                  // 1틱 = 0.5us
#endif
  zr_servoAngle() = angle;
}

// 팔을 (도)로 움직인다. 바퀴가 돌고 있으면 먼저 세우고 0.1초 기다린다.
// 팔이 다 움직일 때까지 기다린다 (같은 각도면 바로 끝).
// 팔 빠르기(armStepMs)가 0보다 크면 1도씩 천천히 움직인다.
// 처음 한 번(현재 각도를 모를 때)은 바로 그 각도로 보내고 armMoveMs만큼 기다린다.
inline void zr_armAngle(int angle) {
  angle = zr_clamp(angle, 0, 180);
  if (zr_moving()) { zr_stop(); zr_waitMs(100); }
  int cur = zr_servoAngle();
  if (cur == angle) return;
  int stepMs = zr_cfg().armStepMs;
  if (cur < 0 || stepMs <= 0) {
    zr_servoWrite(angle);
    zr_waitMs((unsigned long)zr_cfg().armMoveMs);
    return;
  }
  int dir = angle > cur ? 1 : -1;
  while (cur != angle) {
    cur += dir;
    zr_servoWrite(cur);
    zr_waitMs((unsigned long)stepMs);
  }
  zr_waitMs(100);   // 마지막 자리 잡기
}

// 팔 [올리기(처음 각도)/내리기(치울 때 각도)]
inline void zr_arm(int pos) {
  zr_armAngle(pos == ZR_ARM_SWEEP ? zr_cfg().armSweep : zr_cfg().armHome);
}

// 팔로 물건 치우기: 멈춤 → 내리기 → 올리기
inline void zr_armSweep() {
  zr_arm(ZR_ARM_SWEEP);
  zr_arm(ZR_ARM_HOME);
}

// ⚙ 팔 빠르기: 1도에 (ms). 0이면 한 번에, 최대 50
inline void zr_setArmSpeed(int msPerDeg) {
  zr_cfg().armStepMs = zr_clamp(msPerDeg, 0, 50);
}

inline void zr_setArm(int home, int sweep) {
  zr_cfg().armHome = zr_clamp(home, 0, 180);
  zr_cfg().armSweep = zr_clamp(sweep, 0, 180);
  zr_armAngle(zr_cfg().armHome);
}

// ======================= 시작 =======================
inline void zr_begin() {
  static bool done = false;
  if (done) return;
  done = true;
  pinMode(ZR_PIN_STBY, OUTPUT);
  digitalWrite(ZR_PIN_STBY, LOW);
  pinMode(ZR_PIN_A_IN1, OUTPUT); pinMode(ZR_PIN_A_IN2, OUTPUT); pinMode(ZR_PIN_A_PWM, OUTPUT);
  pinMode(ZR_PIN_B_IN1, OUTPUT); pinMode(ZR_PIN_B_IN2, OUTPUT); pinMode(ZR_PIN_B_PWM, OUTPUT);
  zr_stop();
#if ZR_MATCH_PWM_FREQ && defined(TCCR2B) && defined(__AVR_ATmega328P__)
  // D3·D11은 Timer2(기본 490Hz), D5·D6은 Timer0(약 977Hz).
  // Timer2 분주비를 64 → 32로 바꾸면 16MHz/32/510 = 약 980Hz가 되어 좌우가 같아진다.
  // Timer0은 millis()/delay()가 써서 건드리지 않는다.
  TCCR2B = (TCCR2B & 0xF8) | 0x03;
#endif
  digitalWrite(ZR_PIN_STBY, HIGH);
  pinMode(ZR_PIN_IR_LEFT, INPUT);
  pinMode(ZR_PIN_IR_RIGHT, INPUT);
  pinMode(ZR_PIN_US_TRIG, OUTPUT);
  digitalWrite(ZR_PIN_US_TRIG, LOW);
  pinMode(ZR_PIN_US_ECHO, INPUT);
  pinMode(LED_BUILTIN, OUTPUT);
  Wire.begin();
  zr_colorConnect();
}

// ======================= 설정 블록 =======================
// ⚙ 바퀴 설정: 좌우 [그대로/바꾸기], 왼쪽 [그대로/뒤집기], 오른쪽 [그대로/뒤집기]
inline void zr_setWheelConfig(int swap, int invLeft, int invRight) {
  zr_cfg().swapWheels = swap != 0;
  zr_cfg().invertLeft = invLeft != 0;
  zr_cfg().invertRight = invRight != 0;
  zr_stop();
}

// ⚙ 직진 맞추기: 빠른 쪽 바퀴를 줄인다 (50~100%)
inline void zr_setTrim(int leftPct, int rightPct) {
  zr_cfg().trimLeft = zr_clamp(leftPct, 50, 100);
  zr_cfg().trimRight = zr_clamp(rightPct, 50, 100);
}

// ⚙ 선 따라가기 빠르기
inline void zr_setLineSpeed(int go, int turn) {
  zr_cfg().goSpeed = zr_clamp(go, 0, 100);
  zr_cfg().turnSpeed = zr_clamp(turn, 0, 100);
}

// ⚙ 피해 가기 시간
inline void zr_setDetour(float turnSec, float sideSec, float passSec) {
  zr_cfg().turnSec = turnSec < 0 ? 0 : (turnSec > 10 ? 10 : turnSec);
  zr_cfg().sideSec = sideSec < 0 ? 0 : (sideSec > 10 ? 10 : sideSec);
  zr_cfg().passSec = passSec < 0 ? 0 : (passSec > 10 ? 10 : passSec);
}

// ⚙ 장애물 빠르기
inline void zr_setObstacleSpeed(int spin, int go) {
  zr_cfg().spinSpeed = zr_clamp(spin, 0, 100);
  zr_cfg().pushSpeed = zr_clamp(go, 0, 100);
}

// ======================= 주행 블록 =======================
// [왼쪽/오른쪽] 바퀴 [앞으로/뒤로] (%)
inline void zr_wheel(int side, int dir, int pct) {
  pct = zr_clamp(pct, 0, 100);
  int v = dir == ZR_BACKWARD ? -pct : pct;
  if (side == ZR_RIGHT) zr_wheels(zr_req()[0], v);
  else                  zr_wheels(v, zr_req()[1]);
}

// 로봇 [앞으로/뒤로/제자리 왼쪽 돌기/제자리 오른쪽 돌기] (%)
inline void zr_drive(int dir, int pct) {
  pct = zr_clamp(pct, 0, 100);
  switch (dir) {
    case ZR_BACKWARD:   zr_wheels(-pct, -pct); break;
    case ZR_SPIN_LEFT:  zr_wheels(-pct, pct);  break;
    case ZR_SPIN_RIGHT: zr_wheels(pct, -pct);  break;
    default:            zr_wheels(pct, pct);   break;
  }
}

// 로봇 [ ] (%) 로 (초) 동안 움직이고 멈추기 (최대 10초)
inline void zr_driveFor(int dir, int pct, float sec) {
  zr_drive(dir, pct);
  zr_waitMs(zr_secToMs(sec, 10));
  zr_stop();
}

// ======================= 선 따라가기 (2회차) =======================
// 로봇 [앞으로 가기/왼쪽으로 꺾기/오른쪽으로 꺾기/멈추기] — 선 따라가기 빠르기를 쓴다
inline void zr_move(int action) {
  int go = zr_cfg().goSpeed, in = zr_cfg().turnSpeed;
  switch (action) {
    case ZR_GO:         zr_wheels(go, go); break;
    case ZR_TURN_LEFT:  zr_wheels(in, go); break;
    case ZR_TURN_RIGHT: zr_wheels(go, in); break;
    default:            zr_stop();         break;
  }
}

// 검은 선 따라가기 (한 번 부를 때마다 바퀴 방향만 정한다. 반복 안에 넣는다)
// 두 IR 사이에 선이 오는 방식: 선을 밟은 쪽으로 꺾는다. 둘 다 밟거나 둘 다 안 밟으면 앞으로.
inline void zr_followLine() {
  int l = zr_seesLine(ZR_LEFT), r = zr_seesLine(ZR_RIGHT);
  if (l && !r)      zr_move(ZR_TURN_LEFT);
  else if (r && !l) zr_move(ZR_TURN_RIGHT);
  else              zr_move(ZR_GO);
}

// ⚙ 부드럽게 따라가기: 기본 %, 꺾는 세기 %
inline void zr_setSmooth(int base, int gain) {
  zr_cfg().smoothBase = zr_clamp(base, 0, 100);
  zr_cfg().smoothGain = zr_clamp(gain, 0, 100);
}

// 검은 선 부드럽게 따라가기 (비례 제어. 반복 안에 넣는다)
//   차이 = 오른쪽 검은 정도 − 왼쪽 검은 정도   (−100 ~ 100)
//   왼쪽 바퀴 = 기본 + 세기 × 차이/100,  오른쪽 바퀴 = 기본 − 세기 × 차이/100
// 오른쪽 센서가 선에 조금 걸리면 조금, 많이 걸리면 많이 오른쪽으로 꺾는다.
// 바퀴는 뒤로 돌지 않는다 (0~100%).
inline void zr_followLineSmooth() {
  ZrConfig& c = zr_cfg();
  int e = zr_blackness(ZR_RIGHT) - zr_blackness(ZR_LEFT);
  int d = (int)((long)c.smoothGain * e / 100);
  zr_wheels(zr_clamp(c.smoothBase + d, 0, 100), zr_clamp(c.smoothBase - d, 0, 100));
}

// 검은 선 나올 때까지 앞으로 가기 (최대 초). 찾았으면 1
inline int zr_findLine(float maxSec) {
  unsigned long until = millis() + zr_secToMs(maxSec, 10);
  zr_wheels(zr_cfg().pushSpeed, zr_cfg().pushSpeed);
  int found = 0;
  while ((long)(millis() - until) < 0) {
    if (zr_seesLine(ZR_LEFT) || zr_seesLine(ZR_RIGHT)) { found = 1; break; }
  }
  zr_stop();
  return found;
}

// ======================= 신호등 (4회차) =======================
// 빨간 불이면 멈추고 초록 불이 나올 때까지 기다리기 (최대 초, 60초까지). 초록을 봤으면 1
inline int zr_waitRedLight(float maxSec) {
  if (!zr_colorIs(ZR_RED)) return 0;
  zr_stop();
  unsigned long until = millis() + zr_secToMs(maxSec, 60);
  while ((long)(millis() - until) < 0) {
    if (zr_colorIs(ZR_GREEN)) return 1;
  }
  return 0;
}

// ======================= 장애물 (3회차) =======================
// 물건이 (cm)보다 멀어질 때까지 멈춰서 기다리기 (최대 초, 30초까지). 멀어졌으면 1
inline int zr_waitClear(int cm, float maxSec) {
  zr_stop();
  unsigned long until = millis() + zr_secToMs(maxSec, 30);
  while ((long)(millis() - until) < 0) {
    if (!zr_obstacleWithin(cm)) return 1;
  }
  return 0;
}

// 물건 밀기 (초) 동안 (최대 10초)
inline void zr_push(float sec) {
  zr_wheels(zr_cfg().pushSpeed, zr_cfg().pushSpeed);
  zr_waitMs(zr_secToMs(sec, 10));
  zr_stop();
}

inline void zr_spin(int dir, float sec) {
  int s = zr_cfg().spinSpeed;
  if (dir == ZR_LEFT) zr_wheels(-s, s); else zr_wheels(s, -s);
  zr_waitMs(zr_secToMs(sec, 10));
  zr_stop();
}

inline void zr_forwardFor(float sec) {
  zr_wheels(zr_cfg().pushSpeed, zr_cfg().pushSpeed);
  zr_waitMs(zr_secToMs(sec, 10));
  zr_stop();
}

// [오른쪽/왼쪽]으로 피해 가기: 옆으로 비키기 → 지나가기 → 선 쪽으로 → 선 찾기 → 방향 맞추기
inline int zr_detour(int dir) {
  ZrConfig& c = zr_cfg();
  int back = dir == ZR_LEFT ? ZR_RIGHT : ZR_LEFT;
  zr_stop();
  zr_spin(dir, c.turnSec);
  zr_forwardFor(c.sideSec);
  zr_spin(back, c.turnSec);
  zr_forwardFor(c.passSec);
  zr_spin(back, c.turnSec);
  int found = zr_findLine(c.findSec);
  if (found) zr_spin(dir, c.turnSec);
  zr_stop();
  return found;
}

// ======================= 출발 신호 =======================
// [손을 초음파 앞에 / 파란 카드를 컬러 센서에] 대면 (초) 뒤 출발.
// 손: 5cm 안에 0.3초 이상. 카드: 파랑이 0.3초 이상. 기다리는 동안 보드 LED가 깜빡인다.
inline void zr_waitStart(int mode, float delaySec) {
  zr_stop();
  unsigned long seen = 0;
  for (;;) {
    bool on = mode == ZR_START_COLOR ? zr_colorIs(ZR_BLUE) : zr_obstacleWithin(5);
    unsigned long now = millis();
    digitalWrite(LED_BUILTIN, (now / 500) % 2);
    if (on) {
      if (seen == 0) seen = now ? now : 1;
      if (now - seen >= 300) break;
    } else {
      seen = 0;
    }
  }
  unsigned long until = millis() + zr_secToMs(delaySec, 10);
  while ((long)(millis() - until) < 0) digitalWrite(LED_BUILTIN, (millis() / 100) % 2);
  digitalWrite(LED_BUILTIN, LOW);
}

// ======================= 확인용 =======================
// 센서 값을 시리얼 모니터(9600)로 보낸다. 0.2초에 한 번만 보낸다.
inline void zr_printSensors() {
  static unsigned long last = 0;
  if (millis() - last < 200) return;
  last = millis();
  zr_colorUpdate();
  ZrColor& c = zr_color();
  Serial.print(F("IR L="));   Serial.print(zr_irValue(ZR_LEFT));
  Serial.print(F(" R="));     Serial.print(zr_irValue(ZR_RIGHT));
  Serial.print(F(" | 거리=")); Serial.print(zr_distance());
  Serial.print(F("cm | 색 R/G/B%="));
  Serial.print(c.pr); Serial.print('/'); Serial.print(c.pg); Serial.print('/'); Serial.print(c.pb);
  Serial.print(F(" 밝기=")); Serial.print(c.c);
  Serial.print(F(" → "));
  static const char* const names[] = {"없음", "빨강", "초록", "파랑"};
  Serial.println(c.ok ? names[c.stable & 3] : "컬러센서 연결 안 됨");
}

#endif  // ZETIN_ROBOT_H
