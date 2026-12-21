/*
 * 04_FullMission — 전체 미션 (mBlock 예제 05_전체미션과 같은 동작)
 * 출발 신호(초음파 5cm 안에 손) → 3초 뒤 출발
 * 반복: 빨간 불이면 초록까지 기다리기 → 15cm 안에 물건이면 팔로 치우기 → 아니면 검은 선 따라가기
 */
#include <ZetinRobot.h>

void setup() {
  zr_begin();
  zr_setWheelConfig(0, 0, 0);   // 02_WheelCheck로 찾은 값
  zr_setTrim(100, 100);         // 직진 맞추기
  zr_setLineThreshold(90);      // 03_IRCalibrate로 찾은 값
  zr_setLineSpeed(30, 10);
  zr_setArm(90, 170);
  zr_waitStart(ZR_START_HAND, 3);
}

void loop() {
  zr_waitRedLight(20);
  if (zr_obstacleWithin(15)) {
    zr_armSweep();
    zr_waitClear(20, 5);
  } else {
    zr_followLine();
  }
}
