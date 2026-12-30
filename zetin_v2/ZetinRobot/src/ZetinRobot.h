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
#if defined(__AVR__)
#include <avr/eeprom.h>
#endif

#define ZETIN_ROBOT_VERSION "2.7.6"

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

// 로봇 화면을 쓰는 프로그램이면 기다리는 동안에도 값을 보낸다
inline void zr_sendScreen();
inline bool& zr_screenOn() {
  static bool on = false;
  return on;
}
inline void zr_idle() { if (zr_screenOn()) zr_sendScreen(); }

inline void zr_waitMs(unsigned long ms) {
  unsigned long t0 = millis();
  while (millis() - t0 < ms) zr_idle();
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
  int armSweep = 0;          // 치울 때 각도: 서보 축을 정면에서 볼 때 시계 방향 90도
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

// 컬러 센서 선이 헐거우면 Wire가 응답을 끝없이 기다려서 로봇 전체가 멈춘다. 3ms만 기다리게 한다.
// (이 기능이 없는 옛날 Wire에서는 아무것도 하지 않는다)
template <class W> inline auto zr_wireTimeout(W& w, int) -> decltype(w.setWireTimeout(3000UL, true)) {
  w.setWireTimeout(3000UL, true);
}
template <class W> inline void zr_wireTimeout(W&, long) {}

inline void zr_wireBegin() {
  Wire.begin();
  zr_wireTimeout(Wire, 0);
}

// 통신이 중간에 끊기면 컬러 센서가 SDA를 LOW로 붙잡고 있을 때가 있다. RESET을 눌러도 센서는
// 꺼지지 않아서 그대로 막혀 있다. SCL을 최대 9번 흔들면 센서가 SDA를 놓는다.
inline void zr_wireUnstick() {
  if (digitalRead(SDA) == HIGH) return;
  Wire.end();
  pinMode(SDA, INPUT_PULLUP);
  pinMode(SCL, INPUT_PULLUP);
  for (uint8_t i = 0; i < 9 && digitalRead(SDA) == LOW; i++) {
    digitalWrite(SCL, LOW);
    pinMode(SCL, OUTPUT);
    delayMicroseconds(5);
    pinMode(SCL, INPUT_PULLUP);
    delayMicroseconds(5);
  }
  // 끝 신호(STOP): SCL이 HIGH일 때 SDA를 LOW에서 HIGH로
  digitalWrite(SDA, LOW);
  pinMode(SDA, OUTPUT);
  delayMicroseconds(5);
  pinMode(SDA, INPUT_PULLUP);
  delayMicroseconds(5);
  zr_wireBegin();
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
  zr_wireUnstick();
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

// ======================= 설정 저장 (EEPROM) =======================
// 멘토가 ⚙ 블록으로 맞춘 값은 로봇(UNO의 EEPROM)에 남는다. 전원을 끄거나 새 코드를
// 올려도 지워지지 않아서, 학생 프로그램에는 ⚙ 블록이 없어도 된다.
struct ZrSaved {
  uint16_t magic;
  uint8_t version;
  uint8_t trimL, trimR;
  int16_t lineL, lineR;
  uint8_t go, turn;
  uint8_t armHome, armSweep;
  uint16_t turnMs, sideMs, passMs;
  uint8_t red, green;
  uint8_t sum;
};
#define ZR_SAVE_MAGIC   0x5A52
#define ZR_SAVE_VERSION 3   // 1, 2: 팔 기본값을 바꾸기 전에 저장한 값
#define ZR_SAVE_ADDR    0

inline uint8_t zr_savedSum(const ZrSaved& v) {
  const uint8_t* p = (const uint8_t*)&v;
  uint8_t x = 0x5A;
  for (uint8_t i = 0; i < sizeof(ZrSaved) - 1; i++) x = (uint8_t)(x * 31 + p[i]);
  return x;
}

inline bool& zr_hasSaved() {
  static bool ok = false;
  return ok;
}

// 지금 설정을 로봇에 저장한다. 바뀐 바이트만 쓰므로 반복 안에 있어도 EEPROM이 닳지 않는다.
inline void zr_saveSettings() {
  ZrConfig& c = zr_cfg();
  ZrSaved v;
  memset(&v, 0, sizeof(v));
  v.magic = ZR_SAVE_MAGIC;
  v.version = ZR_SAVE_VERSION;
  v.trimL = c.trimLeft;    v.trimR = c.trimRight;
  v.lineL = zr_line().th[0]; v.lineR = zr_line().th[1];
  v.go = c.goSpeed;        v.turn = c.turnSpeed;
  v.armHome = c.armHome;   v.armSweep = c.armSweep;
  v.turnMs = (uint16_t)(c.turnSec * 1000.0f + 0.5f);
  v.sideMs = (uint16_t)(c.sideSec * 1000.0f + 0.5f);
  v.passMs = (uint16_t)(c.passSec * 1000.0f + 0.5f);
  v.red = zr_color().th[ZR_RED]; v.green = zr_color().th[ZR_GREEN];
  v.sum = zr_savedSum(v);
#if defined(__AVR__)
  eeprom_update_block(&v, (void*)ZR_SAVE_ADDR, sizeof(v));
#endif
  zr_hasSaved() = true;
}

// 저장된 설정을 읽는다. 저장한 적이 없거나 깨졌으면 기본값을 그대로 쓴다.
inline void zr_loadSettings() {
#if defined(__AVR__)
  ZrSaved v;
  eeprom_read_block(&v, (const void*)ZR_SAVE_ADDR, sizeof(v));
  if (v.magic != ZR_SAVE_MAGIC || v.version < 1 || v.version > ZR_SAVE_VERSION || v.sum != zr_savedSum(v)) return;
  // 옛날 기본값(1: 170도, 2: 10도)만 새 기본값으로 바꾼다. 직접 맞춘 값은 그대로 둔다
  if (v.armHome == 90 && ((v.version == 1 && v.armSweep == 170) || (v.version == 2 && v.armSweep == 10))) v.armSweep = 0;
  ZrConfig& c = zr_cfg();
  c.trimLeft = v.trimL;    c.trimRight = v.trimR;
  zr_line().th[0] = v.lineL; zr_line().th[1] = v.lineR;
  c.goSpeed = v.go;        c.turnSpeed = v.turn;
  c.armHome = v.armHome;   c.armSweep = v.armSweep;
  c.turnSec = v.turnMs / 1000.0f;
  c.sideSec = v.sideMs / 1000.0f;
  c.passSec = v.passMs / 1000.0f;
  zr_color().th[ZR_RED] = v.red; zr_color().th[ZR_GREEN] = v.green;
  zr_hasSaved() = true;
#endif
}

// ======================= 시작 =======================
inline void zr_begin() {
  static bool done = false;
  if (done) return;
  done = true;
  // Hold D9 low until the first servo command enables Timer1 PWM.
  if (!zr_servoOn()) {
    digitalWrite(9, LOW);
    pinMode(9, OUTPUT);
  }
  pinMode(ZR_PIN_STBY, OUTPUT);
  digitalWrite(ZR_PIN_STBY, LOW);
  pinMode(ZR_PIN_A_IN1, OUTPUT); pinMode(ZR_PIN_A_IN2, OUTPUT); pinMode(ZR_PIN_A_PWM, OUTPUT);
  pinMode(ZR_PIN_B_IN1, OUTPUT); pinMode(ZR_PIN_B_IN2, OUTPUT); pinMode(ZR_PIN_B_PWM, OUTPUT);
  zr_stop();
  zr_loadSettings();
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
  zr_wireBegin();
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
    zr_idle();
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
    zr_idle();
    digitalWrite(LED_BUILTIN, (now / 500) % 2);
    if (on) {
      if (seen == 0) seen = now ? now : 1;
      if (now - seen >= 300) break;
    } else {
      seen = 0;
    }
  }
  unsigned long until = millis() + zr_secToMs(delaySec, 10);
  while ((long)(millis() - until) < 0) {
    zr_idle();
    digitalWrite(LED_BUILTIN, (millis() / 100) % 2);
  }
  digitalWrite(LED_BUILTIN, LOW);
}

// ======================= 쉬운 블록 (학생용, 수업 확장) =======================
// 로봇 [앞으로/뒤로/왼쪽으로/오른쪽으로] 가기, 빠르기 (%)
// 왼쪽·오른쪽은 안쪽 바퀴를 느리게 돌려서 꺾는다. 비율은 ⚙ 선 따라가기 빠르기의 꺾을 때/갈 때 (기본 10/30 = 1/3).
// 꺾을 때가 갈 때보다 크거나 같으면 두 바퀴가 같은 빠르기가 된다(꺾이지 않는다). 갈 때가 0이면 1/3을 쓴다.
inline void zr_easyGo(int dir, int pct) {
  pct = zr_clamp(pct, 0, 100);
  int go = zr_cfg().goSpeed, turn = zr_cfg().turnSpeed;
  int in = go > 0 ? zr_clamp((int)((long)pct * turn / go), 0, pct) : pct / 3;
  switch (dir) {
    case 1:  zr_wheels(-pct, -pct); break;
    case 2:  zr_wheels(in, pct);    break;
    case 3:  zr_wheels(pct, in);    break;
    default: zr_wheels(pct, pct);   break;
  }
}

// 물건 [밀어내기/팔로 치우기/피해 가기]. 항상 먼저 멈춘다.
#define ZR_WAY_PUSH   0
#define ZR_WAY_ARM    1
#define ZR_WAY_DETOUR 2
inline void zr_easyClear(int way) {
  zr_stop();
  zr_waitMs(300);
  if (way == ZR_WAY_PUSH) {
    zr_push(1);
  } else if (way == ZR_WAY_DETOUR) {
    zr_detour(ZR_RIGHT);
  } else {
    // 팔 위치를 모르는 첫 번째에는 처음 각도로 먼저 보낸다 (그래야 천천히 내려간다)
    if (zr_servoAngle() < 0) zr_arm(ZR_ARM_HOME);
    zr_armSweep();
    zr_waitClear(20, 5);
  }
}

// 초록 불까지 멈춰서 기다리기 (시간 제한 없음. 색을 못 읽어도 출발하지 않는다)
inline void zr_easyWaitGreen() {
  zr_stop();
  while (!zr_colorIs(ZR_GREEN)) zr_idle();
}

// ⚙ 센서 값 보기: 처음 한 번은 로봇에 저장된 설정을, 그다음부터 센서 값을 보낸다
inline void zr_printSensors();
inline void zr_mentorPrint() {
  static bool shown = false;
  if (!shown) {
    shown = true;
    ZrConfig& c = zr_cfg();
    Serial.println(zr_hasSaved() ? F("[설정] 저장된 값") : F("[설정] 저장 안 됨 (기본값)"));
    Serial.print(F("직진 ")); Serial.print(c.trimLeft); Serial.print('/'); Serial.print(c.trimRight);
    // 로봇 화면은 앞에서 본 그림이라 로봇의 오른쪽 센서가 화면 왼쪽에 있다. ⚙ 블록과 같은 순서로 보여 준다.
    Serial.print(F(" | 선 기준(화면 왼쪽/오른쪽) ")); Serial.print(zr_line().th[1]); Serial.print('/'); Serial.print(zr_line().th[0]);
    Serial.print(F(" | 선 빠르기 ")); Serial.print(c.goSpeed); Serial.print('/'); Serial.print(c.turnSpeed);
    Serial.print(F(" | 팔 ")); Serial.print(c.armHome); Serial.print('/'); Serial.print(c.armSweep);
    Serial.print(F(" | 피해 가기 ")); Serial.print(c.turnSec); Serial.print('/'); Serial.print(c.sideSec);
    Serial.print('/'); Serial.print(c.passSec);
    Serial.print(F(" | 색 ")); Serial.print(zr_color().th[ZR_RED]); Serial.print('/');
    Serial.println(zr_color().th[ZR_GREEN]);
  }
  zr_printSensors();
}

// ======================= 센서 연결 확인 =======================
// IR: 핀을 위로 당겼다 놓은 값과 아래로 당겼다 놓은 값을 비교한다. 센서가 있으면 두 번 다
// 센서 값으로 돌아오고, 선이 빠졌으면 당긴 쪽에 그대로 남는다.
inline bool zr_irConnected(int side) {
  uint8_t pin = side == ZR_RIGHT ? ZR_PIN_IR_RIGHT : ZR_PIN_IR_LEFT;
  pinMode(pin, INPUT_PULLUP);
  analogRead(pin);
  pinMode(pin, INPUT);
  delayMicroseconds(50);
  int up = analogRead(pin);
  digitalWrite(pin, LOW);
  pinMode(pin, OUTPUT);
  analogRead(pin);
  pinMode(pin, INPUT);
  delayMicroseconds(50);
  int down = analogRead(pin);
  return up - down < 200;
}

// 초음파: 쉬는 동안 ECHO는 센서가 LOW로 잡고 있다. 선이 빠졌으면 풀업 때문에 HIGH가 된다.
// 반사를 기다리는 중에도 잠깐 HIGH라서 3번 연속일 때만 빠졌다고 본다.
inline bool zr_sonarConnected() {
  static uint8_t miss = 0;
  pinMode(ZR_PIN_US_ECHO, INPUT_PULLUP);
  delayMicroseconds(20);
  bool high = digitalRead(ZR_PIN_US_ECHO) == HIGH;
  pinMode(ZR_PIN_US_ECHO, INPUT);
  if (high) { if (miss < 3) miss++; } else miss = 0;
  return miss < 3;
}

// ======================= 로봇 화면 (mBlock 무대) =======================
// mBlock "업로드 모드 방송"(arduino_broadcast 0.1.12)과 같은 형식으로 값을 보낸다.
//   FF 55 [길이] 00 01 46 02 [이름 길이] 이름 [값 길이] 값 0D 0A
// 그 확장의 broadcast()는 한 번에 0.1초씩 멈추기 때문에 직접 보낸다. 속도는 115200.
inline void zr_sendText(const char* name, const char* value) {
  uint8_t n = strlen(name), v = strlen(value);
  Serial.write((uint8_t)0xFF); Serial.write((uint8_t)0x55);
  Serial.write((uint8_t)(6 + n + v));
  Serial.write((uint8_t)0); Serial.write((uint8_t)1); Serial.write((uint8_t)0x46); Serial.write((uint8_t)2);
  Serial.write(n); Serial.print(name);
  Serial.write(v); Serial.print(value);
  Serial.println();
}

// 연결된 센서면 숫자, 아니면 X
inline void zr_sendValue(const char* name, int value, bool connected = true) {
  char num[7];
  itoa(value, num, 10);
  zr_sendText(name, connected ? num : "X");
}

// 팔이 처음 각도에서 치울 때 각도 쪽으로 움직인 정도 (도)
inline int zr_armMoved() {
  ZrConfig& c = zr_cfg();
  if (zr_servoAngle() < 0) return 0;
  int d = zr_servoAngle() - c.armHome;
  return c.armSweep < c.armHome ? -d : d;
}

// 로봇 화면 켜기: 블록은 한 번만 놓는다. mBlock의 _loop()와 기다리는 함수들이 zr_idle()로 계속 부른다.
// 센서 값은 0.15초에 한 번, 팔 각도는 0.05초에 한 번 보낸다.
//   L, R: 검은 선이 보이면 1 / LV, RV: IR 숫자 / CM: 거리 / C: 색 번호 / A: 팔이 움직인 각도
inline void zr_sendScreen() {
  static unsigned long last = 0, lastArm = 0;
  static bool busy = false;
  if (busy) return;
  busy = true;
  zr_screenOn() = true;
  unsigned long now = millis();
  if (now - lastArm >= 50) {
    lastArm = now;
    zr_sendValue("A", zr_armMoved());
  }
  zr_colorUpdate();
  if (now - last >= 150) {
    last = now;
    bool l = zr_irConnected(ZR_LEFT), r = zr_irConnected(ZR_RIGHT), us = zr_sonarConnected();
    zr_sendValue("L", zr_seesLine(ZR_LEFT), l);
    zr_sendValue("R", zr_seesLine(ZR_RIGHT), r);
    zr_sendValue("LV", zr_irValue(ZR_LEFT), l);
    zr_sendValue("RV", zr_irValue(ZR_RIGHT), r);
    zr_sendValue("CM", zr_distance(), us);
    zr_sendValue("C", zr_colorCode(), zr_color().ok);
  }
  busy = false;
}

// ======================= 확인용 =======================
// 센서 값을 시리얼 모니터(9600)로 보낸다. 0.2초에 한 번만 보낸다.
inline void zr_printSensors() {
  static unsigned long last = 0;
  if (millis() - last < 200) return;
  last = millis();
  zr_colorUpdate();
  ZrColor& c = zr_color();
  Serial.print(F("IR 화면 왼쪽=")); Serial.print(zr_irValue(ZR_RIGHT));  // 로봇의 오른쪽 센서 (앞에서 본 화면)
  Serial.print(F(" 오른쪽="));    Serial.print(zr_irValue(ZR_LEFT));
  Serial.print(F(" | 거리=")); Serial.print(zr_distance());
  Serial.print(F("cm | 색 R/G/B%="));
  Serial.print(c.pr); Serial.print('/'); Serial.print(c.pg); Serial.print('/'); Serial.print(c.pb);
  Serial.print(F(" 밝기=")); Serial.print(c.c);
  Serial.print(F(" → "));
  static const char* const names[] = {"없음", "빨강", "초록", "파랑"};
  Serial.println(c.ok ? names[c.stable & 3] : "컬러센서 연결 안 됨");
}

#endif  // ZETIN_ROBOT_H
