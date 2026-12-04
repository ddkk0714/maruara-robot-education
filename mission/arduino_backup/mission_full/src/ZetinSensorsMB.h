/*
 * ZetinSensorsMB.h — mBlock(블록코딩)용 간단 함수 모음
 * --------------------------------------------------------------
 * 블록 1개 = 함수 1개로 바로 연결되도록 만든 얇은 포장(facade)입니다.
 *  - 모든 함수는 int를 주고받음 (블록 입력/출력이 단순해짐)
 *  - setup 코드가 없어도 동작: 처음 호출될 때 센서를 자동으로 초기화(lazy init)
 *    → 학생이 블록을 어떤 순서로 써도 "begin을 안 불러서 안 됨" 문제가 없음
 *  - 전역 객체를 static으로 만들므로 .ino(메인 스케치) 한 곳에서만 include 하세요.
 *
 * mBlock 블록 transcode 예)
 *   include : <Wire.h>  그리고  "src/ZetinSensorsMB.h"
 *   code    : zs_irLeft()          (값 블록)
 *             zs_colorIs(1)        (참/거짓 블록, 1=빨강)
 */
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "ZetinSensors.h"

// 블록 드롭다운에서 쓰는 값
#define ZS_LEFT   0
#define ZS_RIGHT  1
#define ZS_NONE   0
#define ZS_RED    1
#define ZS_GREEN  2
#define ZS_BLUE   3
// 라인 상태값: 0=선 없음, 1=왼쪽만, 2=오른쪽만, 3=둘 다

static ZLineSensor  zs_line_obj;
static ZUltrasonic  zs_sonar_obj;
static ZColorSensor zs_color_obj;

static inline ZLineSensor &zs_line() {
  static bool ready = false;
  if (!ready) { zs_line_obj.begin(); ready = true; }
  return zs_line_obj;
}
static inline ZUltrasonic &zs_sonar() {
  static bool ready = false;
  if (!ready) { zs_sonar_obj.begin(); ready = true; }
  return zs_sonar_obj;
}
static inline ZColorSensor &zs_color() {
  static bool ready = false;
  if (!ready) { zs_color_obj.begin(); ready = true; }
  return zs_color_obj;
}

// ───────── IR 라인센서 ─────────
static inline int  zs_irLeft()                       { return zs_line().readLeft(); }          // 0~1023
static inline int  zs_irRight()                      { return zs_line().readRight(); }         // 0~1023
static inline int  zs_irValue(int side)              { return zs_line().readRaw(side ? 1 : 0); }
static inline int  zs_irIsBlack(int side)            { return zs_line().isBlack(side ? 1 : 0) ? 1 : 0; }
static inline void zs_irSetThreshold(int value)      { zs_line().setThreshold(value); }
static inline void zs_irSetThresholdSide(int side, int value) { zs_line().setThreshold(side ? 1 : 0, value); }
static inline void zs_irSetBlackIsHigh(int high)     { zs_line().setBlackIsHigh(high != 0); }
static inline int  zs_lineState()                    { return (int)zs_line().state(); }        // 0~3
static inline int  zs_lineIs(int st)                 { return zs_lineState() == st ? 1 : 0; }
static inline int  zs_lineLastSeen()                 { return (int)zs_line().lastSeen(); }     // 0/1/2

// ───────── 초음파센서 ─────────
static inline int  zs_distanceCm()                   { return zs_sonar().readCm(); }
static inline int  zs_obstacleWithin(int cm)         { return zs_sonar().isObstacleWithin(cm) ? 1 : 0; }
static inline void zs_setMaxDistance(int cm)         { zs_sonar().setMaxDistance(cm); }

// ───────── 컬러센서 ─────────
static inline int  zs_colorCode()                    { return (int)zs_color().color(); }       // 0~3
static inline int  zs_colorIs(int c)                 { return zs_colorCode() == c ? 1 : 0; }
static inline int  zs_colorPercent(int ch) {         // ch: 1=빨강 2=초록 3=파랑
  if (ch == ZS_GREEN) return zs_color().greenPercent();
  if (ch == ZS_BLUE)  return zs_color().bluePercent();
  return zs_color().redPercent();
}
static inline int  zs_colorBrightness()              { return zs_color().clear(); }
static inline void zs_colorSetThreshold(int c, int percent) {
  zs_color().setColorThreshold((ZColorSensor::Color)constrain(c, 0, 3), (uint8_t)constrain(percent, 0, 100));
}
static inline int  zs_colorConnected()               { zs_color().update(); return zs_color().isConnected() ? 1 : 0; }
