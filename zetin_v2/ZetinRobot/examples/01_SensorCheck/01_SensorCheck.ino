/*
 * 01_SensorCheck — 센서 값 보기 (USB 전원만으로 됨)
 * 시리얼 모니터 9600. 0.2초마다 IR(로봇 화면 기준 왼쪽/오른쪽), 초음파 거리, 컬러 비율과 판단 결과를 보낸다.
 *
 * 확인할 것 (로봇을 실제 높이로 바닥에 둔다. 바퀴를 띄우면 IR 값이 커져서 흰색도 검은색처럼 나온다)
 *  - IR: 흰 바닥 20~40, 검은 테이프 150 이상이면 기준 90이 맞다
 *  - 초음파: 손을 10/15/30cm에 대 보고 실제 거리와 비슷한지
 *  - 컬러: 빨강·초록 카드를 센서 아래 약 1cm에 대면 "빨강"/"초록"
 */
#include <ZetinRobot.h>

void setup() {
  Serial.begin(9600);
  zr_begin();
  Serial.println(F("ZETIN 로봇 센서 확인 (ZetinRobot " ZETIN_ROBOT_VERSION ")"));
}

void loop() {
  zr_printSensors();
}
