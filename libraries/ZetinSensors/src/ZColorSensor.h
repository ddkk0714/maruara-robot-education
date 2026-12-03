/*
 * ZColorSensor.h — TCS34725 컬러센서 (신호등 빨강/초록 인식)
 * --------------------------------------------------------------
 * - 외부 라이브러리 없이 Wire(I2C)만 사용 → mBlock 확장에 넣기 쉬움
 * - R/G/B 비율(%)로 색 판별: "가장 큰 채널" + "그 채널 비율이 기준값 이상" → 학생에게 설명하기 쉬움
 *     예) 빨강 비율이 45% 이상이고 빨강이 가장 크면 → 빨강
 * - 밝기(Clear)가 너무 낮으면(센서가 들렸거나 가려짐) → NONE
 * - 같은 색이 연속 N번(기본 2번) 나와야 확정 → 잠깐 스친 색에 반응하지 않음
 * - 센서가 빠져 있어도 프로그램이 멈추지 않음 (1초마다 재연결 시도, 빠르게 실패)
 *
 * 레지스터 참고: TCS3472 데이터시트 (주소 0x29, ID 0x44/0x4D)
 */
#pragma once
#include <Arduino.h>
#include <Wire.h>
#include "ZetinPins.h"

class ZColorSensor {
public:
  enum Color : uint8_t { NONE = 0, RED = 1, GREEN = 2, BLUE = 3 };
  enum Gain : uint8_t { GAIN_1X = 0, GAIN_4X = 1, GAIN_16X = 2, GAIN_60X = 3 };

  explicit ZColorSensor(TwoWire &wire = Wire, uint8_t addr = ZS_COLOR_I2C_ADDR)
    : _wire(&wire), _addr(addr), _ok(false), _id(0),
      _intMs(24), _atime(0xF6), _gain(GAIN_4X),
      _lastSampleMs(0), _lastRetryMs(0),
      _c(0), _r(0), _g(0), _b(0), _pr(0), _pg(0), _pb(0),
      _minClear(30), _stableN(2), _candidate(NONE), _candCount(0), _stable(NONE), _instant(NONE) {
    _th[RED] = 45; _th[GREEN] = 42; _th[BLUE] = 45; _th[NONE] = 100;
  }

  // integrationMs: 측정 1회 시간(3~614ms). 짧을수록 빠르지만 어두우면 부정확
  bool begin(uint16_t integrationMs = 24, Gain gain = GAIN_4X) {
    _wire->begin();
#if defined(WIRE_HAS_TIMEOUT)
    _wire->setWireTimeout(3000, true);   // 배선 불량 시 I2C에서 영원히 멈추는 것 방지
#endif
    setIntegrationTimeVar(integrationMs);
    _gain = gain;
    return connect();
  }

  bool isConnected() const { return _ok; }
  uint8_t chipId() const { return _id; }

  // 새 측정값이 준비됐으면 읽어온다. 새 값을 읽었으면 true
  // (아래 값 함수들이 자동으로 호출하므로 직접 부를 필요는 없음)
  bool update() {
    unsigned long now = millis();
    if (!_ok) {
      if (now - _lastRetryMs >= 1000) { _lastRetryMs = now; connect(); }
      if (!_ok) return false;
    }
    if (now - _lastSampleMs < _intMs) return false;

    uint8_t buf[9];  // STATUS, C(L,H), R(L,H), G(L,H), B(L,H)
    if (!readRegs(REG_STATUS, buf, 9)) {
      _ok = false;               // 센서 빠짐 → 다음 update에서 재연결
      _lastRetryMs = now;
      resetClassification();
      return false;
    }
    if (!(buf[0] & STATUS_AVALID)) return false;
    _lastSampleMs = now;
    _c = (uint16_t)buf[1] | ((uint16_t)buf[2] << 8);
    _r = (uint16_t)buf[3] | ((uint16_t)buf[4] << 8);
    _g = (uint16_t)buf[5] | ((uint16_t)buf[6] << 8);
    _b = (uint16_t)buf[7] | ((uint16_t)buf[8] << 8);

    uint32_t sum = (uint32_t)_r + _g + _b;
    if (sum == 0) { _pr = _pg = _pb = 0; }
    else {
      _pr = (uint8_t)(((uint32_t)_r * 100UL + sum / 2) / sum);
      _pg = (uint8_t)(((uint32_t)_g * 100UL + sum / 2) / sum);
      _pb = (uint8_t)(((uint32_t)_b * 100UL + sum / 2) / sum);
    }
    _instant = classify();
    if (_instant == _candidate) {
      if (_candCount < 255) _candCount++;
    } else {
      _candidate = _instant;
      _candCount = 1;
    }
    if (_candCount >= _stableN) _stable = _candidate;
    return true;
  }

  // ───────── 원시값 ─────────
  uint16_t red()   { update(); return _r; }
  uint16_t green() { update(); return _g; }
  uint16_t blue()  { update(); return _b; }
  uint16_t clear() { update(); return _c; }   // 전체 밝기

  // ───────── 비율(%) : R+G+B 중 각 색의 비율 ─────────
  uint8_t redPercent()   { update(); return _pr; }
  uint8_t greenPercent() { update(); return _pg; }
  uint8_t bluePercent()  { update(); return _pb; }

  // 너무 밝아서 값이 꽉 찼는지 (true면 gain을 낮추거나 센서를 바닥에서 조금 띄우기)
  bool saturated() {
    update();
    uint32_t maxCount = 1024UL * (uint32_t)(256 - _atime);
    if (maxCount > 65535UL) maxCount = 65535UL;
    return _c >= maxCount;
  }

  // ───────── 색 판별 ─────────
  Color color()    { update(); return _stable; }    // 확정된 색 (신호등 판단에 사용)
  Color rawColor() { update(); return _instant; }   // 방금 측정한 색 (확정 전)
  bool isColor(Color c) { return color() == c; }
  bool isRed()   { return isColor(RED); }
  bool isGreen() { return isColor(GREEN); }

  // ───────── 설정 ─────────
  // 해당 색으로 판별할 최소 비율(%). 예) setColorThreshold(RED, 50)
  void setColorThreshold(Color c, uint8_t percent) {
    if (c == NONE || c > BLUE) return;
    _th[c] = constrain(percent, 34, 100);   // 34% 미만이면 "가장 큰 채널" 조건만 남아 의미 없음
  }
  uint8_t colorThreshold(Color c) const { return (c >= RED && c <= BLUE) ? _th[c] : 0; }

  // 이 밝기(Clear) 미만이면 NONE (센서가 들리거나 검은 바닥일 때)
  void setMinBrightness(uint16_t clearValue) { _minClear = clearValue; }
  // 같은 색이 몇 번 연속 나와야 확정할지 (1이면 즉시)
  void setStableCount(uint8_t n) { _stableN = n < 1 ? 1 : n; }

  void setGain(Gain g) {
    _gain = g;
    if (_ok) write8(REG_CONTROL, (uint8_t)_gain);
  }
  void setIntegrationTime(uint16_t ms) {
    setIntegrationTimeVar(ms);
    if (_ok) write8(REG_ATIME, _atime);
  }
  uint16_t integrationTimeMs() const { return _intMs; }

private:
  static const uint8_t CMD = 0x80, CMD_AUTOINC = 0xA0;
  static const uint8_t REG_ENABLE = 0x00, REG_ATIME = 0x01, REG_CONTROL = 0x0F,
                       REG_ID = 0x12, REG_STATUS = 0x13;
  static const uint8_t ENABLE_PON = 0x01, ENABLE_AEN = 0x02, STATUS_AVALID = 0x01;

  void setIntegrationTimeVar(uint16_t ms) {
    if (ms < 3) ms = 3;
    if (ms > 614) ms = 614;
    uint16_t cycles = (uint16_t)((ms * 10UL + 12) / 24);   // 1 cycle = 2.4ms
    if (cycles < 1) cycles = 1;
    if (cycles > 256) cycles = 256;
    _atime = (uint8_t)(256 - cycles);
    _intMs = (uint16_t)((cycles * 24UL + 9) / 10);
  }

  bool connect() {
    _ok = false;
    resetClassification();
    uint8_t id;
    if (!readRegs(REG_ID, &id, 1)) return false;   // 응답 없음 = 미연결 (빠르게 실패)
    _id = id;
    if (!write8(REG_ATIME, _atime)) return false;
    if (!write8(REG_CONTROL, (uint8_t)_gain)) return false;
    if (!write8(REG_ENABLE, ENABLE_PON)) return false;
    delay(3);                                        // 데이터시트: PON 후 2.4ms 대기
    if (!write8(REG_ENABLE, ENABLE_PON | ENABLE_AEN)) return false;
    _lastSampleMs = millis();                        // 첫 측정은 integration time 후
    _ok = true;
    return true;
  }

  void resetClassification() {
    _candidate = NONE; _candCount = 0; _stable = NONE; _instant = NONE;
  }

  Color classify() const {
    if (_c < _minClear) return NONE;
    Color dom = RED; uint8_t p = _pr;
    if (_pg > p) { dom = GREEN; p = _pg; }
    if (_pb > p) { dom = BLUE;  p = _pb; }
    return (p >= _th[dom]) ? dom : NONE;
  }

  bool write8(uint8_t reg, uint8_t val) {
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)(CMD | reg));
    _wire->write(val);
    return _wire->endTransmission() == 0;
  }
  bool readRegs(uint8_t reg, uint8_t *buf, uint8_t n) {
    _wire->beginTransmission(_addr);
    _wire->write((uint8_t)(CMD_AUTOINC | reg));
    if (_wire->endTransmission() != 0) return false;
    if (_wire->requestFrom((uint8_t)_addr, (uint8_t)n) != n) return false;
    for (uint8_t i = 0; i < n; i++) buf[i] = (uint8_t)_wire->read();
    return true;
  }

  TwoWire *_wire;
  uint8_t _addr;
  bool _ok;
  uint8_t _id;
  uint16_t _intMs;
  uint8_t _atime;
  Gain _gain;
  unsigned long _lastSampleMs, _lastRetryMs;
  uint16_t _c, _r, _g, _b;
  uint8_t _pr, _pg, _pb;
  uint8_t _th[4];
  uint16_t _minClear;
  uint8_t _stableN;
  Color _candidate;
  uint8_t _candCount;
  Color _stable, _instant;
};
