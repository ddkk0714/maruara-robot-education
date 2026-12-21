/*
 * 05_PwmVoltageCheck — 모터 PWM과 전압 확인 (배터리 ON, 바퀴를 띄운다)
 *
 * IR·초음파를 전혀 쓰지 않고 바퀴 속도를 직접 정한다. (바퀴를 띄우면 IR이 흰색을 검은색으로 읽는 문제와 무관)
 * 1초마다 시리얼 모니터(9600)에 보낸다:
 *   - 요청한 % → 실제로 쓴 PWM 값(0~255)
 *   - D3(PWMA)·D5(PWMB) 핀을 보드가 직접 재서 구한 주파수(Hz)와 듀티(%)
 *     (출력 핀의 HIGH/LOW 시간을 pulseIn으로 잰다. 선을 따로 연결할 필요 없음)
 *   - 보드 5V 전압 (내부 1.1V 기준으로 계산)
 *   - 배터리 전압을 알려 주면 모터 양끝에서 재야 할 예상 평균 전압 (= 배터리 × 듀티)
 *
 * 시리얼 모니터 입력 (끝에 Enter. 줄 끝 설정은 "새 줄" 또는 "Both NL & CR")
 *   30      두 바퀴 모두 앞으로 30%
 *   l50     왼쪽 바퀴만 50%  (뒤로는 l-50)
 *   r50     오른쪽 바퀴만 50%
 *   s       멈추기
 *   v6.0    배터리 전압 알려 주기 (멀티미터로 잰 값). 예상 모터 전압 계산에 씀
 *   t95,100 직진 맞추기 (왼쪽 %, 오른쪽 %)
 *
 * 멀티미터 (DC V): 모터 단자 두 개에 대고 잰다. 예상 평균 전압과 비슷하면 정상.
 *   왼쪽·오른쪽 듀티가 같은데 전압이 크게 다르면 → 모터 드라이버/배선 문제
 *   듀티부터 다르면 → 코드(설정) 문제
 */
#include <ZetinRobot.h>

#define WHEEL_SWAP      0   // 02_WheelCheck로 찾은 값
#define WHEEL_INV_LEFT  0
#define WHEEL_INV_RIGHT 0

float battery = 0;          // v 명령으로 입력
String line;

// 보드 전원(Vcc) 재기: 내부 1.1V 기준을 Vcc 기준으로 읽어서 역산
long readVccMv() {
#if defined(__AVR_ATmega328P__)
  ADMUX = _BV(REFS0) | _BV(MUX3) | _BV(MUX2) | _BV(MUX1);
  delay(2);
  ADCSRA |= _BV(ADSC);
  while (bit_is_set(ADCSRA, ADSC)) {}
  long r = ADCL;
  r |= ADCH << 8;
  analogReference(DEFAULT);
  analogRead(A0);            // 기준 전압을 원래대로 되돌림
  return r > 0 ? 1125300L / r : 0;
#else
  return 0;
#endif
}

// 핀의 PWM을 직접 잰다. 0% 또는 100%면 펄스가 없어서 레벨만 알려 준다.
void measure(uint8_t pin, const __FlashStringHelper* name, const __FlashStringHelper* side) {
  unsigned long hi = pulseIn(pin, HIGH, 10000UL);
  unsigned long lo = pulseIn(pin, LOW, 10000UL);
  Serial.print(name); Serial.print('('); Serial.print(side); Serial.print(F(") "));
  if (hi == 0 || lo == 0) {
    Serial.print(digitalRead(pin) ? F("항상 HIGH (100%)") : F("항상 LOW (0%)"));
  } else {
    float period = hi + lo;
    Serial.print(1000000.0 / period, 0); Serial.print(F("Hz 듀티 "));
    Serial.print(hi * 100.0 / period, 1); Serial.print('%');
    if (battery > 0) {
      Serial.print(F(" → 예상 모터 전압 "));
      Serial.print(battery * hi / period, 2); Serial.print('V');
    }
  }
  Serial.println();
}

void handle(String s) {
  s.trim();
  if (s.length() == 0) return;
  char c = s.charAt(0);
  if (c == 's') { zr_stop(); Serial.println(F(">> 멈춤")); }
  else if (c == 'l') { zr_wheels(s.substring(1).toInt(), zr_req()[1]); Serial.println(F(">> 왼쪽 바퀴 변경")); }
  else if (c == 'r') { zr_wheels(zr_req()[0], s.substring(1).toInt()); Serial.println(F(">> 오른쪽 바퀴 변경")); }
  else if (c == 'v') { battery = s.substring(1).toFloat(); Serial.print(F(">> 배터리 ")); Serial.print(battery, 2); Serial.println('V'); }
  else if (c == 't') {
    int comma = s.indexOf(',');
    if (comma > 0) { zr_setTrim(s.substring(1, comma).toInt(), s.substring(comma + 1).toInt()); zr_wheels(zr_req()[0], zr_req()[1]); }
    Serial.print(F(">> 직진 맞추기 ")); Serial.print(zr_cfg().trimLeft); Serial.print('/'); Serial.println(zr_cfg().trimRight);
  }
  else if (c == '-' || (c >= '0' && c <= '9')) { int p = s.toInt(); zr_wheels(p, p); Serial.println(F(">> 두 바퀴 변경")); }
  else Serial.println(F("?? 명령: 30 / l50 / r50 / s / v6.0 / t95,100"));
}

void setup() {
  Serial.begin(9600);
  zr_begin();
  zr_setWheelConfig(WHEEL_SWAP, WHEEL_INV_LEFT, WHEEL_INV_RIGHT);
  Serial.println(F("===== PWM·전압 확인 ====="));
  Serial.println(F("명령: 30(두 바퀴 %) / l50 / r50 / s(멈춤) / v6.0(배터리 V) / t95,100(직진 맞추기)"));
#if ZR_MATCH_PWM_FREQ
  Serial.println(F("PWM 주파수 맞춤: 켜짐 (D3도 약 980Hz)"));
#else
  Serial.println(F("PWM 주파수 맞춤: 꺼짐 (D3 약 490Hz, D5 약 980Hz)"));
#endif
}

void loop() {
  while (Serial.available()) {
    char ch = Serial.read();
    if (ch == '\n' || ch == '\r') { handle(line); line = ""; }
    else if (line.length() < 20) line += ch;
  }
  static unsigned long last = 0;
  if (millis() - last < 1000) return;
  last = millis();

  ZrConfig& c = zr_cfg();
  int reqL = zr_req()[0], reqR = zr_req()[1];
  int outL = (int)((long)reqL * c.trimLeft / 100), outR = (int)((long)reqR * c.trimRight / 100);
  bool leftIsA = !c.swapWheels;
  Serial.println(F("-----"));
  Serial.print(F("요청 왼쪽 ")); Serial.print(reqL); Serial.print(F("% → ")); Serial.print(outL);
  Serial.print(F("% (PWM ")); Serial.print((abs(outL) * 255L + 50) / 100);
  Serial.print(F(")  |  오른쪽 ")); Serial.print(reqR); Serial.print(F("% → ")); Serial.print(outR);
  Serial.print(F("% (PWM ")); Serial.print((abs(outR) * 255L + 50) / 100); Serial.println(')');
  measure(ZR_PIN_A_PWM, F("D3 PWMA"), leftIsA ? F("왼쪽") : F("오른쪽"));
  measure(ZR_PIN_B_PWM, F("D5 PWMB"), leftIsA ? F("오른쪽") : F("왼쪽"));
  Serial.print(F("방향핀 A: D7=")); Serial.print(digitalRead(ZR_PIN_A_IN1)); Serial.print(F(" D8=")); Serial.print(digitalRead(ZR_PIN_A_IN2));
  Serial.print(F("  B: D11=")); Serial.print(digitalRead(ZR_PIN_B_IN1)); Serial.print(F(" D12=")); Serial.print(digitalRead(ZR_PIN_B_IN2));
  Serial.print(F("  STBY D6=")); Serial.println(digitalRead(ZR_PIN_STBY));
  Serial.print(F("보드 5V: ")); Serial.print(readVccMv() / 1000.0, 2); Serial.print('V');
  if (battery == 0) Serial.print(F("   (v6.0 처럼 배터리 전압을 넣으면 예상 모터 전압도 보여 줘요)"));
  Serial.println();
}
