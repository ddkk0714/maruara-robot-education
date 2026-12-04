/*
 * ZLineSensor.h — TCRT5000 IR 센서 2개 라인 감지
 * --------------------------------------------------------------
 * - 아날로그값(0~1023) 읽기 (여러 번 읽어 평균 → 노이즈 감소)
 * - 기준값(threshold)으로 검은색/흰색 판별 + 히스테리시스(경계에서 깜빡임 방지)
 * - 두 센서 상태를 묶은 라인 상태 (없음/왼쪽만/오른쪽만/둘 다)
 * - 마지막으로 선을 본 쪽 기억 → 장애물 회피 후 라인 재탐색에 사용
 * - 캘리브레이션: 흰 바닥/검은 선 값으로 기준값·극성 자동 설정
 *
 * 모듈마다 "검은색일 때 값이 큰지/작은지"가 다를 수 있어 극성(blackIsHigh)을 설정할 수 있습니다.
 * 일반적인 TCRT5000 모듈은 검은색(반사 적음)에서 값이 커집니다 → 기본값 true.
 */
#pragma once
#include <Arduino.h>
#include "ZetinPins.h"

class ZLineSensor {
public:
  enum Side : uint8_t { LEFT = 0, RIGHT = 1 };
  // 비트마스크: bit0=왼쪽 검은색, bit1=오른쪽 검은색
  enum State : uint8_t { NONE = 0, ONLY_LEFT = 1, ONLY_RIGHT = 2, BOTH = 3 };

  ZLineSensor(uint8_t pinLeft = ZS_PIN_IR_LEFT, uint8_t pinRight = ZS_PIN_IR_RIGHT) {
    _pin[LEFT] = pinLeft;
    _pin[RIGHT] = pinRight;
    _th[LEFT] = _th[RIGHT] = ZS_IR_DEFAULT_THRESHOLD;
    _black[LEFT] = _black[RIGHT] = false;
    _blackIsHigh = true;
    _hyst = ZS_IR_DEFAULT_HYSTERESIS;
    _samples = 4;
    _lastSeen = NONE;
    calibrateStart();
  }

  void begin() {
    pinMode(_pin[LEFT], INPUT);
    pinMode(_pin[RIGHT], INPUT);
  }

  // ───────── 값 읽기 ─────────
  // 아날로그값 0~1023 (평균값)
  int readRaw(uint8_t side) {
    side = side ? RIGHT : LEFT;
    uint16_t sum = 0;
    for (uint8_t i = 0; i < _samples; i++) sum += analogRead(_pin[side]);
    return (int)(sum / _samples);
  }
  int readLeft()  { return readRaw(LEFT); }
  int readRight() { return readRaw(RIGHT); }

  // ───────── 판별 ─────────
  // 해당 센서가 검은색(라인) 위에 있는지
  bool isBlack(uint8_t side) {
    side = side ? RIGHT : LEFT;
    _black[side] = judge(side, readRaw(side));
    updateLastSeen();
    return _black[side];
  }
  bool leftOnLine()  { return isBlack(LEFT); }
  bool rightOnLine() { return isBlack(RIGHT); }

  // 두 센서를 한 번에 읽어 상태 반환 (NONE / ONLY_LEFT / ONLY_RIGHT / BOTH)
  State state() {
    _black[LEFT]  = judge(LEFT,  readRaw(LEFT));
    _black[RIGHT] = judge(RIGHT, readRaw(RIGHT));
    updateLastSeen();
    return (State)((_black[LEFT] ? 1 : 0) | (_black[RIGHT] ? 2 : 0));
  }

  // 마지막으로 "한쪽만" 선을 본 방향 (ONLY_LEFT / ONLY_RIGHT, 아직 없으면 NONE)
  // 라인을 놓쳤을 때 어느 쪽으로 돌아야 선을 다시 찾을지 판단하는 데 사용
  State lastSeen() const { return _lastSeen; }
  void clearLastSeen() { _lastSeen = NONE; }

  // ───────── 설정 ─────────
  void setThreshold(int value) { _th[LEFT] = _th[RIGHT] = constrain(value, 0, 1023); }
  void setThreshold(uint8_t side, int value) { _th[side ? RIGHT : LEFT] = constrain(value, 0, 1023); }
  int  threshold(uint8_t side) const { return _th[side ? RIGHT : LEFT]; }

  void setBlackIsHigh(bool high) { _blackIsHigh = high; }
  bool blackIsHigh() const { return _blackIsHigh; }

  void setHysteresis(int h) { _hyst = constrain(h, 0, 200); }
  void setSamples(uint8_t n) { _samples = constrain(n, 1, 16); }

  // ───────── 캘리브레이션 ─────────
  // 방법 1) 흰 바닥 값, 검은 선 값을 직접 넣기 → 중간값을 기준값으로, 극성도 자동 결정
  //         대비가 너무 작으면(센서 높이 이상 등) false
  bool calibrate(int whiteL, int whiteR, int blackL, int blackR) {
    int dL = blackL - whiteL, dR = blackR - whiteR;
    int minGap = 2 * _hyst + 10;
    if (abs(dL) < minGap || abs(dR) < minGap) return false;
    if ((dL > 0) != (dR > 0)) return false;       // 두 센서 극성이 다르면 배선/모듈 확인 필요
    _blackIsHigh = (dL > 0);
    _th[LEFT]  = (whiteL + blackL) / 2;
    _th[RIGHT] = (whiteR + blackR) / 2;
    return true;
  }

  // 방법 2) 로봇을 라인 위로 좌우로 쓸어 넘기며 calibrateSample()을 반복 호출 → calibrateEnd()
  //         최소/최대의 중간값을 기준값으로 설정 (극성은 그대로 유지)
  void calibrateStart() {
    _calMin[LEFT] = _calMin[RIGHT] = 1023;
    _calMax[LEFT] = _calMax[RIGHT] = 0;
  }
  void calibrateSample() {
    for (uint8_t s = 0; s < 2; s++) {
      int v = readRaw(s);
      if (v < _calMin[s]) _calMin[s] = v;
      if (v > _calMax[s]) _calMax[s] = v;
    }
  }
  bool calibrateEnd() {
    int minGap = 2 * _hyst + 10;
    if (_calMax[LEFT] - _calMin[LEFT] < minGap || _calMax[RIGHT] - _calMin[RIGHT] < minGap) return false;
    _th[LEFT]  = (_calMin[LEFT]  + _calMax[LEFT])  / 2;
    _th[RIGHT] = (_calMin[RIGHT] + _calMax[RIGHT]) / 2;
    return true;
  }
  int calMin(uint8_t side) const { return _calMin[side ? RIGHT : LEFT]; }
  int calMax(uint8_t side) const { return _calMax[side ? RIGHT : LEFT]; }

private:
  bool judge(uint8_t side, int v) const {
    int hi = _th[side] + _hyst, lo = _th[side] - _hyst;
    bool prev = _black[side];
    if (_blackIsHigh) {
      if (v >= hi) return true;
      if (v <= lo) return false;
    } else {
      if (v <= lo) return true;
      if (v >= hi) return false;
    }
    return prev;  // 경계 구간에서는 직전 판별 유지
  }
  void updateLastSeen() {
    if (_black[LEFT] && !_black[RIGHT]) _lastSeen = ONLY_LEFT;
    else if (!_black[LEFT] && _black[RIGHT]) _lastSeen = ONLY_RIGHT;
  }

  uint8_t _pin[2];
  int _th[2];
  int _calMin[2], _calMax[2];
  bool _black[2];
  bool _blackIsHigh;
  int _hyst;
  uint8_t _samples;
  State _lastSeen;
};
