/*
 * ZUltrasonic.h — HC-SR04P 초음파 거리 측정
 * --------------------------------------------------------------
 * 교육용으로 다듬은 점
 * - 최대 측정거리 제한(기본 100cm) → 측정 대기 시간이 짧아져 라인트레이싱 루프가 덜 멈춤
 *   (100cm 기준 1회 측정 최대 약 9ms)
 * - 측정 실패(반사 없음) = "멀리 아무것도 없음" → 최대거리 반환 (0을 반환하면 장애물로 오인!)
 * - 최근 3회 측정의 중간값(median) → 튀는 값 제거
 * - 너무 자주 호출하면(25ms 이내) 이전 값을 돌려줌 → 이전 초음파의 잔향 간섭 방지
 */
#pragma once
#include <Arduino.h>
#include "ZetinPins.h"

class ZUltrasonic {
public:
  ZUltrasonic(uint8_t trigPin = ZS_PIN_US_TRIG, uint8_t echoPin = ZS_PIN_US_ECHO)
    : _trig(trigPin), _echo(echoPin), _maxCm(ZS_US_DEFAULT_MAX_CM),
      _minIntervalMs(25), _lastPingMs(0), _hasValue(false), _idx(0), _filtered(ZS_US_DEFAULT_MAX_CM) {
    _buf[0] = _buf[1] = _buf[2] = _maxCm;
  }

  void begin() {
    pinMode(_trig, OUTPUT);
    digitalWrite(_trig, LOW);
    pinMode(_echo, INPUT);
  }

  // 필터링된 거리(cm). 감지된 물체가 없으면 maxDistance() 반환
  int readCm() {
    if (_hasValue && (millis() - _lastPingMs) < _minIntervalMs) return _filtered;
    int v = readRawCm();
    if (!_hasValue) {
      _buf[0] = _buf[1] = _buf[2] = v;
      _hasValue = true;
    } else {
      _buf[_idx] = v;
    }
    _idx = (_idx + 1) % 3;
    _filtered = median3(_buf[0], _buf[1], _buf[2]);
    return _filtered;
  }

  // 1회 측정(필터 없음). 반사가 없으면 maxDistance() 반환
  int readRawCm() {
    digitalWrite(_trig, LOW);
    delayMicroseconds(2);
    digitalWrite(_trig, HIGH);
    delayMicroseconds(10);
    digitalWrite(_trig, LOW);
    unsigned long us = pulseIn(_echo, HIGH, timeoutUs());
    _lastPingMs = millis();
    if (us == 0) return _maxCm;            // 시간 초과 = 범위 안에 물체 없음
    long cm = (long)(us / 58UL);           // 왕복 시간(us) / 58 ≈ cm (20°C)
    if (cm > _maxCm) cm = _maxCm;
    return (int)cm;
  }

  // cm 이내에 장애물이 있는지 (물체가 없으면 항상 false)
  bool isObstacleWithin(int cm) {
    int d = readCm();
    return d < _maxCm && d <= cm;
  }

  // 최대 측정거리(cm) 설정: 10~400
  void setMaxDistance(int cm) {
    _maxCm = constrain(cm, 10, 400);
    _hasValue = false;  // 필터 초기화
  }
  int maxDistance() const { return _maxCm; }

  void setMinInterval(uint16_t ms) { _minIntervalMs = ms; }

private:
  unsigned long timeoutUs() const {
    // 최대거리 왕복시간 + 송신 후 에코 시작까지의 여유
    return (unsigned long)(_maxCm + 5) * 58UL + 2500UL;
  }
  static int median3(int a, int b, int c) {
    if (a > b) { int t = a; a = b; b = t; }
    if (b > c) { int t = b; b = c; c = t; }
    if (a > b) { int t = a; a = b; b = t; }
    return b;
  }

  uint8_t _trig, _echo;
  int _maxCm;
  uint16_t _minIntervalMs;
  unsigned long _lastPingMs;
  bool _hasValue;
  uint8_t _idx;
  int _buf[3];
  int _filtered;
};
