/*
 * 06_MBlockStyle_Decision — mBlock 블록 함수(ZetinSensorsMB.h)로 짠 판단 로직
 * --------------------------------------------------------------
 * mBlock이 블록을 C 코드로 바꾸면 거의 이런 모양이 됩니다.
 * 이 스케치가 Arduino IDE에서 컴파일·동작하면, 같은 함수를 블록에 연결했을 때도 동작해야 정상.
 *
 * 모터는 3번 담당 라이브러리로 붙일 예정이라, 여기서는 "로봇이 할 행동"을 시리얼로 출력합니다.
 * 우선순위: 신호등(빨강) > 장애물 > 라인트레이싱
 */
#include <Wire.h>
#include <ZetinSensorsMB.h>

void setup() {
  Serial.begin(9600);
  zs_irSetThreshold(500);              // 학생이 2회차에 정하는 값
  zs_colorSetThreshold(ZS_RED, 45);    // 4회차 신호등 기준값
  zs_colorSetThreshold(ZS_GREEN, 42);
}

void loop() {
  if (zs_colorIs(ZS_RED)) {
    Serial.println(F("빨간불 → 정지 (초록 나올 때까지 대기)"));
  } else if (zs_obstacleWithin(15)) {
    Serial.print(F("장애물 ")); Serial.print(zs_distanceCm()); Serial.println(F("cm → 정지 후 대응"));
  } else {
    int st = zs_lineState();
    if (st == 1)      Serial.println(F("왼쪽 센서만 선 → 왼쪽으로"));
    else if (st == 2) Serial.println(F("오른쪽 센서만 선 → 오른쪽으로"));
    else if (st == 3) Serial.println(F("둘 다 선 → 교차선/도착선"));
    else {
      // 센서 2개가 선을 사이에 두는 배치: 둘 다 흰색 = 선이 가운데 → 직진
      // (장애물 회피로 선을 벗어났다면 lastSeen 방향으로 돌면서 선을 다시 찾음)
      int last = zs_lineLastSeen();
      Serial.print(F("둘 다 흰색 → 직진"));
      if (last == 1)      Serial.println(F(" (마지막 선: 왼쪽)"));
      else if (last == 2) Serial.println(F(" (마지막 선: 오른쪽)"));
      else                Serial.println();
    }
  }
  delay(100);
}
