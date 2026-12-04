/*
 * ZetinPins.h — 센서 핀 기본값 (임시)
 * --------------------------------------------------------------
 * ※ 하드웨어팀 핀맵 확정 전 임시값입니다. 확정되면 이 파일만 고치면 됩니다.
 * ※ 스케치에서 #include 전에 같은 이름으로 #define 하면 덮어쓸 수 있습니다.
 *      #define ZS_PIN_US_TRIG 7
 *      #include <ZetinSensors.h>
 *
 * Arduino UNO 핀 사용 계획(제안)
 *   A0, A1 : IR 센서 왼쪽/오른쪽 (노션 설계안 기준)
 *   D2, D4 : 초음파 TRIG / ECHO (2026-11-28 공유 후 11-29 재확인한 핀맵)
 *   A4, A5 : 컬러센서 I2C (SDA / SCL) — 고정, 다른 용도로 쓰면 안 됨
 */
#pragma once
#include <Arduino.h>

// ── IR 라인센서 (TCRT5000, 아날로그 출력) ──
#ifndef ZS_PIN_IR_LEFT
#define ZS_PIN_IR_LEFT A0
#endif
#ifndef ZS_PIN_IR_RIGHT
#define ZS_PIN_IR_RIGHT A1
#endif

// ── 초음파센서 (HC-SR04P) ──
#ifndef ZS_PIN_US_TRIG
#define ZS_PIN_US_TRIG 2
#endif
#ifndef ZS_PIN_US_ECHO
#define ZS_PIN_US_ECHO 4
#endif

// ── 컬러센서 (TCS34725, I2C) ──
// UNO는 SDA=A4, SCL=A5 고정. 주소도 칩 고정값(0x29).
#ifndef ZS_COLOR_I2C_ADDR
#define ZS_COLOR_I2C_ADDR 0x29
#endif

// ── 기본 설정값 (테스트 후 조정) ──
#ifndef ZS_IR_DEFAULT_THRESHOLD
#define ZS_IR_DEFAULT_THRESHOLD 500   // 0~1023, 캘리브레이션 전 임시 기준값
#endif
#ifndef ZS_IR_DEFAULT_HYSTERESIS
#define ZS_IR_DEFAULT_HYSTERESIS 20   // 기준값 근처 떨림 방지 폭
#endif
#ifndef ZS_US_DEFAULT_MAX_CM
#define ZS_US_DEFAULT_MAX_CM 100      // 교육용 최대 측정거리(cm). 짧을수록 루프가 덜 멈춤
#endif
