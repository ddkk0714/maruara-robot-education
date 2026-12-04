// SPDX-License-Identifier: MIT
// ZETIN position-control servo, Arduino UNO R3 (ATmega328P), signal D9.
// Backend: Arduino Servo, LGPL-2.1-or-later; see LICENSE-Servo.txt.
#ifndef ZETIN_SERVO_H
#define ZETIN_SERVO_H

#include <Arduino.h>
#include <math.h>
#include "zetin_vendor/Servo.h"

class ZetinServo {
public:
  ZetinServo() : min_(90), max_(90), home_(90), angle_(-1), ready_(false) {}
  ZetinServo(const ZetinServo&) = delete;
  ZetinServo& operator=(const ZetinServo&) = delete;

  // Degrees; fractional inputs are truncated. Invalid input changes nothing.
  // This starts output pulses and commands the configured home position.
  bool begin(float minimum, float maximum, float home) {
    if (!isfinite(minimum) || !isfinite(maximum) || !isfinite(home) ||
        minimum < 0 || maximum > 180 || minimum > maximum ||
        home < minimum || home > maximum) return false;
    if (!ready_ && servo_.attach(9) == INVALID_SERVO) return false;
    min_ = static_cast<int>(minimum);
    max_ = static_cast<int>(maximum);
    home_ = static_cast<int>(home);
    ready_ = true;
    return moveTo(home_);
  }

  // Nonblocking: success means the command was sent, not motion completed.
  // No automatic attach: begin() must succeed first.
  bool moveTo(float angle) {
    if (!ready_ || !isfinite(angle)) return false;
    if (angle < min_) angle = min_;
    if (angle > max_) angle = max_;
    angle_ = static_cast<int>(angle);
    servo_.write(angle_);
    return true;
  }

  bool reset() { return moveTo(home_); }
  bool ready() const { return ready_; }
  int commandAngle() const { return angle_; } // Setpoint, not measured angle.

private:
  Servo servo_;
  int min_, max_, home_, angle_;
  bool ready_;
};

// Shared by every block; avoids duplicate global declarations on code generation.
inline ZetinServo& zetinServo() {
  static ZetinServo instance;
  return instance;
}
#endif
