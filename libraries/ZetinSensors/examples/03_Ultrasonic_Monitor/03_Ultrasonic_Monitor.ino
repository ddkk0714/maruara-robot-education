/*
 * 03_Ultrasonic_Monitor — 초음파 거리 관찰
 * 필터 전(1회 측정)·필터 후(중간값) 거리와 장애물 감지 여부를 출력
 * → 3회차 "초음파센서 거리값 관찰" 시연용 / 감지 기준거리 정할 때 사용
 */
#include <ZetinSensors.h>

ZUltrasonic sonar;               // 기본 핀: TRIG=D2, ECHO=D4
const int OBSTACLE_CM = 15;      // 장애물 감지 기준 (테스트 후 조정)

void setup() {
  Serial.begin(9600);
  sonar.begin();
  sonar.setMaxDistance(100);     // 100cm 넘으면 "없음"(=100)으로 처리
  Serial.println(F("필터후(cm)\t장애물?"));
}

void loop() {
  int d = sonar.readCm();
  Serial.print(d);
  if (d >= sonar.maxDistance()) Serial.print(F(" (없음)"));
  Serial.print('\t');
  Serial.println(sonar.isObstacleWithin(OBSTACLE_CM) ? F("장애물!") : F("-"));
  delay(60);
}
