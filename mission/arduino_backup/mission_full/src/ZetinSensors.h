/*
 * ZetinSensors — ZETIN 교육봉사 로봇 센서 라이브러리
 * --------------------------------------------------------------
 *   ZLineSensor  : TCRT5000 IR ×2 (라인트레이싱)
 *   ZUltrasonic  : HC-SR04P (장애물 거리)
 *   ZColorSensor : TCS34725 (신호등 빨강/초록)
 *
 * 헤더 전용(header-only) 라이브러리입니다. .cpp가 없어서
 *   - Arduino IDE: libraries 폴더에 넣고 #include <ZetinSensors.h>
 *   - mBlock 확장: src/ 에 .h 파일만 올리면 됨 (extras/mblock 참고)
 * 의존성: Arduino 기본 Wire 라이브러리만 사용.
 */
#pragma once
#include "ZetinPins.h"
#include "ZLineSensor.h"
#include "ZUltrasonic.h"
#include "ZColorSensor.h"

#define ZETIN_SENSORS_VERSION "0.1.0"
