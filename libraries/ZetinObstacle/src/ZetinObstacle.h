/*
 * ZetinObstacle - ZETIN 교육용 로봇 3회차 "장애물 미션" 블록용 함수 모음 (Arduino UNO)
 *
 * mBlock 확장 "ZETIN 장애물"의 블록이 이 함수들을 부른다.
 * 모든 동작 함수는 첫 인자로 ZetinMotor 확장과 같은 전역 객체 `drive`를 받는다.
 *
 * 안전 규칙 (12/4 회의)
 *  - 서보(로봇 팔)는 로봇이 멈췄을 때만 움직인다 → 팔 블록은 항상 먼저 모터를 정지한다.
 *  - 블록이 끝없이 멈춰 있지 않도록, 기다리는 블록에는 모두 최대 시간이 있다.
 *
 * 의존: ZetinMotor.h(모터), ZetinServo.h(D9 서보), ZetinSensorsMB.h(초음파·IR)
 */
#ifndef ZETIN_OBSTACLE_H
#define ZETIN_OBSTACLE_H

#include <Arduino.h>
#include "ZetinMotor.h"
#include "ZetinServo.h"
#include "ZetinSensorsMB.h"

// 방향 드롭다운 값
#define ZO_RIGHT 0
#define ZO_LEFT  1
// 팔 드롭다운 값
#define ZO_ARM_DOWN 0   // 치우는 각도로 내리기
#define ZO_ARM_UP   1   // 기본 각도로 올리기

// ---- 조정값 (설정 블록으로 바꾼다) ----
struct ZetinObstacleConfig {
  int   turnSpeed  = 45;    // 제자리 회전 속도 %
  int   driveSpeed = 30;    // 직진 속도 %
  float turnSec    = 0.4;   // 90도쯤 도는 시간
  float sideSec    = 0.8;   // 옆으로 비켜 가는 거리(시간)
  float passSec    = 1.2;   // 장애물 옆을 지나가는 거리(시간)
  float lineMaxSec = 3.0;   // 선을 찾으며 직진하는 최대 시간
  int   armHome    = 90;    // 팔 기본 각도 (올린 상태)
  int   armSweep   = 170;   // 팔 치우기 각도 (내린 상태)
  float armMoveSec = 0.7;   // 팔이 움직이는 데 기다리는 시간
};

inline ZetinObstacleConfig& zo_cfg() {
  static ZetinObstacleConfig c;
  return c;
}

// 시간(초) 동안 기다리기. 음수·너무 큰 값은 막는다.
inline void zo_wait(float sec) {
  if (!(sec > 0)) return;
  if (sec > 10) sec = 10;
  delay((unsigned long)(sec * 1000.0f));
}

inline int zo_clampPct(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
inline int zo_clampDeg(int v) { return v < 0 ? 0 : (v > 180 ? 180 : v); }

// ---------------- 감지 ----------------

// 〈앞 (cm) 안에 장애물이 있나?〉
inline int zo_obstacleWithin(int cm) {
  return zs_obstacleWithin(cm);
}

// 앞이 (cm)보다 멀어질 때까지 멈춰서 기다리기 (최대 maxSec초). 사라졌으면 1
inline int zo_waitUntilClear(ZetinDrive& drive, int cm, float maxSec) {
  drive.stop();
  if (maxSec > 30) maxSec = 30;
  unsigned long until = millis() + (unsigned long)(maxSec * 1000.0f);
  while ((long)(millis() - until) < 0) {
    if (zs_distanceCm() > cm) return 1;
    delay(30);
  }
  return zs_distanceCm() > cm ? 1 : 0;
}

// ---------------- 로봇 팔 (서보) ----------------

// 팔 준비: 처음 한 번만 서보를 켠다. 범위는 기본·치우기 각도 사이로 제한한다.
inline bool zo_armReady() {
  ZetinServo& s = zetinServo();
  if (s.ready()) return true;
  int a = zo_clampDeg(zo_cfg().armHome), b = zo_clampDeg(zo_cfg().armSweep);
  int lo = a < b ? a : b, hi = a < b ? b : a;
  return s.begin(lo, hi, a);
}

// [로봇 팔 (내리기/올리기)] — 항상 모터를 먼저 멈춘다
inline void zo_arm(ZetinDrive& drive, int pos) {
  drive.stop();
  delay(100);                       // 바퀴가 멈춘 뒤 팔을 움직인다
  if (!zo_armReady()) return;
  zetinServo().moveTo(pos == ZO_ARM_DOWN ? zo_cfg().armSweep : zo_cfg().armHome);
  zo_wait(zo_cfg().armMoveSec);
}

// [로봇 팔로 장애물 치우기] = 멈춤 → 내리기 → 올리기
inline void zo_armSweep(ZetinDrive& drive) {
  zo_arm(drive, ZO_ARM_DOWN);
  zo_arm(drive, ZO_ARM_UP);
}

// [로봇 팔 설정: 기본 (도) 치우기 (도)]
inline void zo_setArm(int homeDeg, int sweepDeg) {
  zo_cfg().armHome  = zo_clampDeg(homeDeg);
  zo_cfg().armSweep = zo_clampDeg(sweepDeg);
  // 이미 켜진 서보도 새 범위로 다시 설정
  ZetinServo& s = zetinServo();
  if (s.ready()) {
    int a = zo_cfg().armHome, b = zo_cfg().armSweep;
    s.begin(a < b ? a : b, a < b ? b : a, a);
  }
}

// ---------------- 밀어내기 ----------------

// [장애물 밀어내기 (초) 동안] — 앞으로 밀고 멈춘다
inline void zo_push(ZetinDrive& drive, float sec) {
  drive.forward(zo_clampPct(zo_cfg().driveSpeed));
  zo_wait(sec);
  drive.stop();
}

// ---------------- 피해 가기 ----------------

inline void zo_turn(ZetinDrive& drive, int dir, float sec) {
  int sp = zo_clampPct(zo_cfg().turnSpeed);
  if (dir == ZO_LEFT) drive.turnLeft(sp); else drive.turnRight(sp);
  zo_wait(sec);
  drive.stop();
}

inline void zo_forward(ZetinDrive& drive, float sec) {
  drive.forward(zo_clampPct(zo_cfg().driveSpeed));
  zo_wait(sec);
  drive.stop();
}

// [검은 선을 찾을 때까지 앞으로 (최대 초)] — 찾으면 1, 시간이 지나면 0
inline int zo_findLine(ZetinDrive& drive, float maxSec) {
  if (maxSec > 10) maxSec = 10;
  unsigned long until = millis() + (unsigned long)(maxSec * 1000.0f);
  drive.forward(zo_clampPct(zo_cfg().driveSpeed));
  int found = 0;
  while ((long)(millis() - until) < 0) {
    if (zs_irIsBlack(0) || zs_irIsBlack(1)) { found = 1; break; }
    delay(5);
  }
  drive.stop();
  return found;
}

// [검은 선 따라가기] — 한 번 부를 때마다 바퀴 방향만 정한다 (멈춰서 기다리지 않음).
// 두 IR 센서 사이에 검은 선이 오는 방식: 왼쪽 센서가 선을 밟으면 왼쪽으로,
// 오른쪽 센서가 밟으면 오른쪽으로 돌고, 아무것도 안 밟았거나 둘 다 밟으면 앞으로.
inline void zo_followLine(ZetinDrive& drive) {
  int sp = zo_clampPct(zo_cfg().driveSpeed);
  bool left = zs_irIsBlack(0), right = zs_irIsBlack(1);
  if (left && !right)      drive.setMotors(sp / 2, sp);   // 왼쪽으로
  else if (right && !left) drive.setMotors(sp, sp / 2);   // 오른쪽으로
  else                     drive.forward(sp);
}

// [장애물 (오른쪽/왼쪽)으로 피해 가기]
// 옆으로 비키기 → 장애물 옆 지나가기 → 다시 선 쪽으로 → 선 찾기 → 선 방향으로 돌기
inline int zo_detour(ZetinDrive& drive, int dir) {
  int back = (dir == ZO_LEFT) ? ZO_RIGHT : ZO_LEFT;
  ZetinObstacleConfig& c = zo_cfg();
  drive.stop();
  zo_turn(drive, dir, c.turnSec);      // 피할 쪽으로 돌기
  zo_forward(drive, c.sideSec);        // 옆으로 비키기
  zo_turn(drive, back, c.turnSec);     // 원래 방향으로
  zo_forward(drive, c.passSec);        // 장애물 옆 지나가기
  zo_turn(drive, back, c.turnSec);     // 선 쪽으로 돌기
  int found = zo_findLine(drive, c.lineMaxSec);
  if (found) zo_turn(drive, dir, c.turnSec);  // 선과 같은 방향으로 맞추기
  drive.stop();
  return found;
}

// [피해 가기 설정: 회전 (초) 비키기 (초) 지나가기 (초)]
inline void zo_setDetour(float turnSec, float sideSec, float passSec) {
  zo_cfg().turnSec = turnSec;
  zo_cfg().sideSec = sideSec;
  zo_cfg().passSec = passSec;
}

// [검은 선 기준값 (값)] — 선 찾기에 쓰는 IR 기준값 (기본 500)
inline void zo_setLineThreshold(int value) {
  zs_irSetThreshold(value);
}

// [장애물 동작 속도: 회전 (%) 직진 (%)]
inline void zo_setSpeed(int turnPct, int drivePct) {
  zo_cfg().turnSpeed  = zo_clampPct(turnPct);
  zo_cfg().driveSpeed = zo_clampPct(drivePct);
}

#endif
