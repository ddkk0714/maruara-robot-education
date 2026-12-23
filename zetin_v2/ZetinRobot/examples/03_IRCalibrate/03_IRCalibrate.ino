/*
 * 03_IRCalibrate — IR 기준값 찾기 (USB 전원만으로 됨)
 * 로봇을 실제 높이로 바닥에 둔다 (바퀴를 띄우면 값이 커져서 틀린다).
 * 시리얼 모니터 9600:
 *   두 IR을 흰 바닥 위에 두고 w 전송
 *   두 IR을 검은 테이프 위에 두고 b 전송 (테이프가 좁으면 검은 종이나 테이프 여러 줄)
 * → 로봇 기준 왼쪽(L)/오른쪽(R) 기준값과 공통 추천값을 알려 준다. 공통값을 "⚙ 검은 선 기준 숫자"에 넣는다.
 */
#include <ZetinRobot.h>

int wL = -1, wR = -1, bL = -1, bR = -1;

int avg(int side) {
  long sum = 0;
  for (int i = 0; i < 30; i++) { sum += zr_irValue(side); delay(10); }
  return (int)(sum / 30);
}

void setup() {
  Serial.begin(9600);
  zr_begin();
  Serial.println(F("흰 바닥 위: w  /  검은 테이프 위: b"));
}

void loop() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'w') { wL = avg(ZR_LEFT); wR = avg(ZR_RIGHT); Serial.print(F("흰색  L=")); Serial.print(wL); Serial.print(F(" R=")); Serial.println(wR); }
  else if (c == 'b') { bL = avg(ZR_LEFT); bR = avg(ZR_RIGHT); Serial.print(F("검은색 L=")); Serial.print(bL); Serial.print(F(" R=")); Serial.println(bR); }
  else return;
  if (wL < 0 || bL < 0) return;
  if (bL - wL < 40 || bR - wR < 40) {
    Serial.println(F("[다시] 흰색과 검은색 차이가 40보다 작아요. 실제 높이인지, 검은색이 큰 값인지 확인하세요."));
    return;
  }
  int tL = (wL + bL) / 2, tR = (wR + bR) / 2;
  int common = max(wL, wR) + (min(bL, bR) - max(wL, wR)) / 2;
  Serial.print(F("기준값 L=")); Serial.print(tL); Serial.print(F(" R=")); Serial.println(tR);
  Serial.print(F("→ 공통 기준값 추천: ")); Serial.print(common);
  Serial.println(F("  (흰색 최댓값과 검은색 최솟값의 가운데)"));
}
