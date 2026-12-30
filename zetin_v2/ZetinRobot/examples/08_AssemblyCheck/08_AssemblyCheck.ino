/*
 * 08_AssemblyCheck — 조립이 끝난 로봇 점검 (센서 + 모터 + 팔)
 *
 * 준비
 *  1. 바퀴를 바닥에서 띄운다. 모터와 팔까지 볼 때는 배터리도 켠다.
 *  2. 업로드하고 시리얼 모니터를 연다. 속도는 9600.
 *  3. 아래 글자 하나를 적고 Enter.
 *
 *   a  전체 점검: 안내대로 따라 하면 마지막에 [정상]/[확인 필요] 표가 나온다
 *   1  센서 값 막대그래프로 보기      2  왼쪽 바퀴      3  오른쪽 바퀴
 *   4  두 바퀴 앞으로                5  팔 움직이기
 *   6  그래프용 숫자 (Tools > Serial Plotter로 본다)
 *   0  멈추기
 *
 * 바퀴는 1.5초만 돌고 저절로 멈춘다. 점검 중에도 0을 보내면 멈추고 메뉴로 돌아간다.
 */
#include <ZetinRobot.h>

const int WHEEL_PCT = 40;          // 점검할 때 바퀴 힘 %
const int IR_MIN_GAP = 40;         // 검은색 값이 흰색보다 이만큼은 커야 정상
const unsigned long WAIT_MS = 20000;  // 카드·손을 기다리는 시간

char mode = '0';

// ---------- 입력 ----------
// 글자 하나를 읽는다. 없으면 0. 줄바꿈과 빈칸은 버린다.
char readKey() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c > ' ') return c;
  }
  return 0;
}

char waitKey() {
  for (;;) {
    char c = readKey();
    if (c) return c;
  }
}

// ---------- 화면 ----------
void menu() {
  Serial.println();
  Serial.println(F("===== 로봇 점검 메뉴 ====="));
  Serial.println(F("a 전체 점검   1 센서 보기   2 왼쪽 바퀴   3 오른쪽 바퀴"));
  Serial.println(F("4 두 바퀴     5 팔          6 그래프      0 멈추기"));
}

// 이름 [#####     ] 값
void bar(const __FlashStringHelper* name, int v, int full) {
  Serial.print(name);
  Serial.print(F(" ["));
  int n = zr_clamp((int)((long)v * 20 / full), 0, 20);
  for (int i = 0; i < 20; i++) Serial.print(i < n ? '#' : ' ');
  Serial.print(F("] "));
  Serial.print(v);
}

void showSensors() {
  Serial.println();
  bar(F("왼쪽 IR  "), zr_irValue(ZR_LEFT), 500);
  Serial.println(zr_seesLine(ZR_LEFT) ? F("  검은색") : F("  흰색"));
  bar(F("오른쪽 IR"), zr_irValue(ZR_RIGHT), 500);
  Serial.println(zr_seesLine(ZR_RIGHT) ? F("  검은색") : F("  흰색"));
  int d = zr_distance();
  bar(F("앞 거리  "), d, 100);
  Serial.println(d >= ZR_US_MAX_CM ? F("  아무것도 없음") : F(" cm"));
  Serial.print(F("보이는 색: "));
  int c = zr_colorCode();
  if (!zr_color().ok) Serial.println(F("컬러 센서 연결 안 됨"));
  else Serial.println(c == ZR_RED ? F("빨강") : c == ZR_GREEN ? F("초록") : c == ZR_BLUE ? F("파랑") : F("없음"));
}

void plotSensors() {
  Serial.print(F("IR_L:"));  Serial.print(zr_irValue(ZR_LEFT));
  Serial.print(F(",IR_R:")); Serial.print(zr_irValue(ZR_RIGHT));
  Serial.print(F(",CM:"));   Serial.println(zr_distance());
}

// ---------- 움직임 ----------
// ms 동안 돌린다. 도중에 0이 오면 바로 멈추고 false.
bool runWheels(int left, int right, unsigned long ms) {
  zr_wheels(left, right);
  unsigned long t0 = millis();
  bool ok = true;
  while (millis() - t0 < ms) {
    if (readKey() == '0') { ok = false; break; }
  }
  zr_stop();
  return ok;
}

// ---------- 전체 점검 ----------
// 결과: 0 안 함, 1 정상, 2 확인 필요
enum { T_IR_L, T_IR_R, T_SONAR, T_COLOR, T_RED, T_GREEN, T_WHEEL_L, T_WHEEL_R, T_ARM, T_COUNT };
uint8_t result[T_COUNT];

void setResult(uint8_t i, bool ok) {
  result[i] = ok ? 1 : 2;
  Serial.println(ok ? F("  → 정상") : F("  → 확인 필요"));
}

// 준비됐는지 묻는다. 0이면 false(점검 중단)
bool ready(const __FlashStringHelper* msg) {
  Serial.println();
  Serial.println(msg);
  Serial.println(F("  준비되면 y"));
  return waitKey() != '0';
}

// 눈으로 본 결과를 묻는다. 0이면 stop을 true로 바꾼다.
bool askYes(const __FlashStringHelper* msg, bool& stop) {
  Serial.print(msg);
  Serial.println(F("  y / n"));
  for (;;) {
    char c = waitKey();
    if (c == 'y' || c == 'Y') return true;
    if (c == 'n' || c == 'N') return false;
    if (c == '0') { stop = true; return false; }
  }
}

int irAverage(int side) {
  long sum = 0;
  for (int i = 0; i < 20; i++) { sum += zr_irValue(side); delay(5); }
  return (int)(sum / 20);
}

// 색 카드가 보일 때까지 기다린다. 0이면 stop.
bool waitColor(int color, bool& stop) {
  unsigned long t0 = millis();
  while (millis() - t0 < WAIT_MS) {
    if (zr_colorIs(color)) return true;
    if (readKey() == '0') { stop = true; return false; }
  }
  return false;
}

void report(int wl, int bl, int wr, int br);

bool checkAll() {
  memset(result, 0, sizeof(result));
  bool stop = false;

  // 1. IR
  if (!ready(F("[1/5] 로봇을 흰 바닥에 내려놓으세요. (IR 센서 두 개 모두 흰색 위)"))) return false;
  int wl = irAverage(ZR_LEFT), wr = irAverage(ZR_RIGHT);
  if (!ready(F("이제 IR 센서 두 개를 모두 검은색 위에 두세요."))) return false;
  int bl = irAverage(ZR_LEFT), br = irAverage(ZR_RIGHT);
  Serial.print(F("왼쪽 IR: 흰색 "));   Serial.print(wl); Serial.print(F(", 검은색 ")); Serial.print(bl);
  setResult(T_IR_L, bl - wl >= IR_MIN_GAP);
  Serial.print(F("오른쪽 IR: 흰색 ")); Serial.print(wr); Serial.print(F(", 검은색 ")); Serial.print(br);
  setResult(T_IR_R, br - wr >= IR_MIN_GAP);

  // 2. 초음파
  Serial.println();
  Serial.println(F("[2/5] 초음파 센서 앞 10cm쯤에 손을 대세요. (20초 안에)"));
  bool seen = false;
  unsigned long t0 = millis(), okFrom = 0;
  while (millis() - t0 < WAIT_MS && !seen) {
    int d = zr_distance();
    if (d >= 5 && d <= 15) {
      if (!okFrom) okFrom = millis();
      seen = millis() - okFrom >= 500;
    } else okFrom = 0;
    if (readKey() == '0') return false;
    delay(30);
  }
  Serial.print(F("거리 ")); Serial.print(zr_distance()); Serial.print(F(" cm"));
  setResult(T_SONAR, seen);

  // 3. 컬러
  Serial.println();
  Serial.print(F("[3/5] 컬러 센서 연결"));
  zr_colorConnect();
  zr_colorUpdate();
  bool colorOk = zr_color().ok;
  setResult(T_COLOR, colorOk);
  if (colorOk) {
    Serial.print(F("빨간 카드를 컬러 센서 아래에 대세요. (20초 안에)"));
    bool r = waitColor(ZR_RED, stop);
    if (stop) return false;
    setResult(T_RED, r);
    Serial.print(F("초록 카드를 대세요. (20초 안에)"));
    bool g = waitColor(ZR_GREEN, stop);
    if (stop) return false;
    setResult(T_GREEN, g);
  }

  // 4. 바퀴
  if (!ready(F("[4/5] 배터리를 켜고 바퀴를 띄우세요. 로봇 뒤에 서서 봅니다."))) return false;
  if (!runWheels(WHEEL_PCT, 0, 1500)) return false;
  bool yes = askYes(F("왼쪽 바퀴만 앞으로 돌았나요?"), stop);
  if (stop) return false;
  setResult(T_WHEEL_L, yes);
  if (!runWheels(0, WHEEL_PCT, 1500)) return false;
  yes = askYes(F("오른쪽 바퀴만 앞으로 돌았나요?"), stop);
  if (stop) return false;
  setResult(T_WHEEL_R, yes);

  // 5. 팔
  if (!ready(F("[5/5] 팔 주위에서 손을 치우세요. 팔이 움직입니다."))) return false;
  if (zr_servoAngle() < 0) zr_arm(ZR_ARM_HOME);
  zr_armSweep();
  yes = askYes(F("팔이 내려갔다가 올라왔나요?"), stop);
  if (stop) return false;
  setResult(T_ARM, yes);

  report(wl, bl, wr, br);
  return true;
}

void line(uint8_t i, const __FlashStringHelper* name, const __FlashStringHelper* hint) {
  Serial.print(result[i] == 1 ? F("[정상]      ") : result[i] == 2 ? F("[확인 필요] ") : F("[안 함]     "));
  Serial.print(name);
  if (result[i] == 2) { Serial.print(F("  → ")); Serial.print(hint); }
  Serial.println();
}

void report(int wl, int bl, int wr, int br) {
  Serial.println();
  Serial.println(F("========== 점검 결과 =========="));
  line(T_IR_L,    F("왼쪽 IR"),     F("A0 선, 센서 높이"));
  line(T_IR_R,    F("오른쪽 IR"),   F("A1 선, 센서 높이"));
  line(T_SONAR,   F("초음파"),      F("TRIG D2, ECHO D4, 5V, GND"));
  line(T_COLOR,   F("컬러 연결"),   F("SDA A4, SCL A5, 전원"));
  line(T_RED,     F("빨강 인식"),   F("카드를 1cm쯤 아래에, 조명"));
  line(T_GREEN,   F("초록 인식"),   F("카드를 1cm쯤 아래에, 조명"));
  line(T_WHEEL_L, F("왼쪽 바퀴"),   F("반대로 돌면 그 모터의 선 두 개를 바꾸기. 다른 쪽이 돌면 A/B 확인"));
  line(T_WHEEL_R, F("오른쪽 바퀴"), F("반대로 돌면 그 모터의 선 두 개를 바꾸기. 다른 쪽이 돌면 A/B 확인"));
  line(T_ARM,     F("팔"),          F("신호 D9, 서보 전원"));
  uint8_t bad = 0;
  for (uint8_t i = 0; i < T_COUNT; i++) if (result[i] == 2) bad++;
  if (bad == 0) Serial.println(F("모두 정상! 이 로봇은 준비 끝."));
  else { Serial.print(F("확인할 곳: ")); Serial.print(bad); Serial.println(F("군데")); }
  if (result[T_IR_L] == 1 && result[T_IR_R] == 1) {
    Serial.print(F("mBlock \"⚙ 검은 선 기준\"에 넣을 값: 화면 왼쪽 "));
    Serial.print((wr + br) / 2);  // 앞에서 본 화면이라 로봇의 오른쪽 센서가 화면 왼쪽
    Serial.print(F(", 화면 오른쪽 "));
    Serial.println((wl + bl) / 2);
  }
}

// ---------- 시작 ----------
void setup() {
  Serial.begin(9600);
  zr_begin();
  menu();
}

void loop() {
  char k = readKey();
  if (k) {
    zr_stop();
    mode = '0';
    switch (k) {
      case 'a': case 'A':
        if (!checkAll()) { zr_stop(); Serial.println(F("점검을 멈췄어요.")); }
        menu();
        break;
      case '1': Serial.println(F("센서 보기 (0을 보내면 멈춤)")); mode = '1'; break;
      case '6': mode = '6'; break;
      case '2': Serial.println(F("왼쪽 바퀴 앞으로"));   runWheels(WHEEL_PCT, 0, 1500); menu(); break;
      case '3': Serial.println(F("오른쪽 바퀴 앞으로")); runWheels(0, WHEEL_PCT, 1500); menu(); break;
      case '4': Serial.println(F("두 바퀴 앞으로"));     runWheels(WHEEL_PCT, WHEEL_PCT, 1500); menu(); break;
      case '5':
        Serial.println(F("팔 움직이기"));
        if (zr_servoAngle() < 0) zr_arm(ZR_ARM_HOME);
        zr_armSweep();
        menu();
        break;
      default: menu(); break;
    }
  }
  static unsigned long last = 0;
  unsigned long gap = mode == '1' ? 700 : 100;
  if (mode != '0' && millis() - last >= gap) {
    last = millis();
    if (mode == '1') showSensors(); else plotSensors();
  }
  if (mode == '1') zr_colorUpdate();   // 색은 두 번 연속 같아야 확정되므로 계속 읽는다
}
