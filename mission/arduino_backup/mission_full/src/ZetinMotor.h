/*
 * ZetinMotor - ZETIN 교육용 로봇 좌우 DC 모터 주행 라이브러리 (Arduino UNO)
 *
 * - 기본 드라이버는 TB6612FNG (로봇 설계안 11/21 기준)
 * - 내부 속도는 -100 ~ 100 (%). 부호가 방향이다. (+ 전진, - 후진)
 * - 학생용 블록은 방향(앞으로/뒤로) + 속도(0~100%) 형태로 쓴다: leftMotor(), rightMotor()
 * - 외부 라이브러리 없이 Arduino 기본 함수(pinMode, digitalWrite, analogWrite)만 쓴다.
 */
#ifndef ZETIN_MOTOR_H
#define ZETIN_MOTOR_H

#include <Arduino.h>

#define ZETIN_NO_PIN 255

// ---- 기본 핀맵 (2026-11-28 공유값) ----
// PWM은 D3, D5. Servo(Timer1)와 PWM 핀은 겹치지 않는다. tone() 등 Timer2 사용 시 D3 영향 확인.
// 스케치에서 #include 앞에 #define 하면 바꿀 수 있다.
#ifndef ZETIN_PIN_L_IN1
#define ZETIN_PIN_L_IN1 7   // TB6612 AIN1
#endif
#ifndef ZETIN_PIN_L_IN2
#define ZETIN_PIN_L_IN2 8   // TB6612 AIN2
#endif
#ifndef ZETIN_PIN_L_PWM
#define ZETIN_PIN_L_PWM 3   // TB6612 PWMA
#endif
#ifndef ZETIN_PIN_R_IN1
#define ZETIN_PIN_R_IN1 11   // TB6612 BIN1
#endif
#ifndef ZETIN_PIN_R_IN2
#define ZETIN_PIN_R_IN2 12   // TB6612 BIN2
#endif
#ifndef ZETIN_PIN_R_PWM
#define ZETIN_PIN_R_PWM 5   // TB6612 PWMB
#endif
#ifndef ZETIN_PIN_STBY
#define ZETIN_PIN_STBY 6    // TB6612 STBY (5V에 직접 묶으면 ZETIN_NO_PIN)
#endif

// 모터 드라이버 배선 방식
enum ZetinDriverType : uint8_t {
  // 방향 핀 2개 + 속도 PWM 핀 1개: TB6612FNG, L298N, L293D
  ZETIN_IN1_IN2_EN = 0,
  // 입력 핀 2개, 둘 다 PWM 핀이어야 함: L9110S, DRV8833, MX1508
  ZETIN_TWO_PWM = 1,
  // 방향 핀 1개 + 속도 PWM 핀 1개: DRV8835(PHASE/EN), Arduino Motor Shield R3
  ZETIN_DIR_PWM = 2,
  ZETIN_NOT_SET = 0xFF
};

// 방향 (mBlock 드롭다운 값으로 쓰기 쉽도록 숫자로 둠)
enum ZetinDirection : uint8_t {
  ZETIN_FORWARD = 0,     // 앞으로
  ZETIN_BACKWARD = 1,    // 뒤로
  ZETIN_TURN_LEFT = 2,   // 제자리 좌회전 (ZetinDrive::move 전용)
  ZETIN_TURN_RIGHT = 3   // 제자리 우회전 (ZetinDrive::move 전용)
};

// 모터 1개
class ZetinMotor {
public:
  ZetinMotor();

  /*
   * 배선 방식별 핀 의미
   *   ZETIN_IN1_IN2_EN : pinA = IN1, pinB = IN2, pinPwm = PWM(EN) 핀
   *   ZETIN_TWO_PWM    : pinA = IA(PWM 핀), pinB = IB(PWM 핀), pinPwm 생략
   *   ZETIN_DIR_PWM    : pinA = DIR, pinB = PWM 핀, pinPwm 생략
   */
  void begin(ZetinDriverType type, uint8_t pinA, uint8_t pinB,
             uint8_t pinPwm = ZETIN_NO_PIN);

  // -100 ~ 100 (%). 범위를 넘으면 잘라낸다. 0이면 stop()과 같다.
  void setSpeed(int percent);
  int getSpeed() const { return _speed; }

  // 학생용: direction = ZETIN_FORWARD(0) / ZETIN_BACKWARD(1), speed = 0 ~ 100
  void run(uint8_t direction, int speed);

  // 전원을 끊고 관성으로 멈춤 (coast)
  void stop();
  // 양 단자를 묶어 바로 멈춤 (short brake). ZETIN_DIR_PWM은 지원하지 않아 stop()과 같다.
  void brake();

  // 모터가 거꾸로 달려서 +가 후진으로 도는 경우 true
  void setInverted(bool inverted) { _inverted = inverted; }

  // 1%일 때 PWM 값(0~255). 바퀴가 실제로 돌기 시작하는 값으로 두면 저속에서도 움직인다.
  void setMinDuty(uint8_t minDuty) { _minDuty = minDuty; }
  // 100%일 때 PWM 값(0~255). 배터리 전압이 모터 정격보다 높을 때 낮춘다.
  // 예: 7.4V 배터리 + 6V TT 모터 -> 약 255 * 6 / 7.4 = 207
  void setMaxDuty(uint8_t maxDuty) { _maxDuty = maxDuty; }

  // 테스트용: 방향과 PWM 값(0~255)을 직접 준다. min/max/inverted가 적용되지 않는다.
  void writeRaw(bool forward, uint8_t duty);

private:
  uint8_t percentToDuty(int absPercent) const;

  ZetinDriverType _type;
  uint8_t _pinA, _pinB, _pinPwm;
  bool _inverted;
  uint8_t _minDuty;
  uint8_t _maxDuty;
  int _speed;
};

// 좌우 모터 2개로 하는 주행
class ZetinDrive {
public:
  ZetinMotor left;
  ZetinMotor right;

  ZetinDrive() : _stbyPin(ZETIN_NO_PIN) {}

  // 기본 핀맵(위 ZETIN_PIN_*)과 TB6612FNG로 초기화. mBlock 확장의 setup에서 이것만 부르면 된다.
  void begin();
  // TB6612FNG 핀을 직접 지정해서 초기화. stby를 5V에 묶었으면 ZETIN_NO_PIN.
  void beginTB6612(uint8_t ain1, uint8_t ain2, uint8_t pwma,
                   uint8_t bin1, uint8_t bin2, uint8_t pwmb,
                   uint8_t stby = ZETIN_NO_PIN);

  // ---- 학생용 블록에 대응 (설계안 4.2) ----
  // [왼쪽 모터 (앞으로/뒤로) (속도)%]
  void leftMotor(uint8_t direction, int speed) { left.run(direction, speed); }
  // [오른쪽 모터 (앞으로/뒤로) (속도)%]
  void rightMotor(uint8_t direction, int speed) { right.run(direction, speed); }
  // [모터 정지]
  void stop();

  // ---- 편의 함수 ----
  void setMotors(int leftPercent, int rightPercent);  // -100 ~ 100
  void forward(int speed);    // 0 ~ 100
  void backward(int speed);
  void turnLeft(int speed);   // 제자리 회전: 왼쪽 후진, 오른쪽 전진
  void turnRight(int speed);  // 제자리 회전: 왼쪽 전진, 오른쪽 후진
  // direction: ZETIN_FORWARD / BACKWARD / TURN_LEFT / TURN_RIGHT
  void move(uint8_t direction, int speed);
  // 지정 시간(ms) 동안 움직인 뒤 멈춤. delay()를 쓰므로 그동안 다른 코드는 멈춘다.
  void moveFor(uint8_t direction, int speed, unsigned long ms);
  void brake();

  // 양쪽 모터에 같은 보정값 적용
  void setMinDuty(uint8_t minDuty) { left.setMinDuty(minDuty); right.setMinDuty(minDuty); }
  void setMaxDuty(uint8_t maxDuty) { left.setMaxDuty(maxDuty); right.setMaxDuty(maxDuty); }

private:
  uint8_t _stbyPin;
};

// ================= 구현 =================
// mBlock 확장에 파일 하나만 넣어도 되도록 헤더에 구현을 같이 둔다 (header-only).
inline int zetinClamp(int v, int lo, int hi) {
  if (v < lo) return lo;
  if (v > hi) return hi;
  return v;
}

// ---------------- ZetinMotor ----------------

inline ZetinMotor::ZetinMotor()
    : _type(ZETIN_NOT_SET), _pinA(ZETIN_NO_PIN), _pinB(ZETIN_NO_PIN),
      _pinPwm(ZETIN_NO_PIN), _inverted(false), _minDuty(0), _maxDuty(255),
      _speed(0) {}

inline void ZetinMotor::begin(ZetinDriverType type, uint8_t pinA, uint8_t pinB,
                       uint8_t pinPwm) {
  _type = type;
  _pinA = pinA;
  _pinB = pinB;
  _pinPwm = pinPwm;

  pinMode(_pinA, OUTPUT);
  pinMode(_pinB, OUTPUT);
  if (_type == ZETIN_IN1_IN2_EN && _pinPwm != ZETIN_NO_PIN) {
    pinMode(_pinPwm, OUTPUT);
  }
  stop();
}

inline uint8_t ZetinMotor::percentToDuty(int absPercent) const {
  if (absPercent <= 0) return 0;
  uint8_t lo = _minDuty;
  uint8_t hi = _maxDuty < lo ? lo : _maxDuty;
  if (absPercent >= 100) return hi;
  // 0% -> lo, 100% -> hi 로 선형 변환 (0%는 위에서 정지로 처리)
  long span = (long)hi - lo;
  return (uint8_t)(lo + (span * absPercent + 50) / 100);
}

inline void ZetinMotor::setSpeed(int percent) {
  percent = zetinClamp(percent, -100, 100);
  if (_type == ZETIN_NOT_SET) {
    _speed = percent;
    return;
  }
  if (percent == 0) {
    stop();
    return;
  }

  bool forward = percent > 0;
  if (_inverted) forward = !forward;
  int absPercent = percent > 0 ? percent : -percent;
  writeRaw(forward, percentToDuty(absPercent));
  _speed = percent;
}

inline void ZetinMotor::run(uint8_t direction, int speed) {
  speed = zetinClamp(speed, 0, 100);
  setSpeed(direction == ZETIN_BACKWARD ? -speed : speed);
}

inline void ZetinMotor::writeRaw(bool forward, uint8_t duty) {
  switch (_type) {
    case ZETIN_IN1_IN2_EN:
      digitalWrite(_pinA, forward ? HIGH : LOW);
      digitalWrite(_pinB, forward ? LOW : HIGH);
      analogWrite(_pinPwm, duty);
      break;

    case ZETIN_TWO_PWM:
      // 한쪽은 PWM, 다른 쪽은 LOW (PWM이 꺼진 구간은 coast)
      if (forward) {
        digitalWrite(_pinB, LOW);
        analogWrite(_pinA, duty);
      } else {
        digitalWrite(_pinA, LOW);
        analogWrite(_pinB, duty);
      }
      break;

    case ZETIN_DIR_PWM:
      digitalWrite(_pinA, forward ? HIGH : LOW);
      analogWrite(_pinB, duty);
      break;

    default:
      break;
  }
}

inline void ZetinMotor::stop() {
  _speed = 0;
  switch (_type) {
    case ZETIN_IN1_IN2_EN:
      analogWrite(_pinPwm, 0);
      digitalWrite(_pinA, LOW);
      digitalWrite(_pinB, LOW);
      break;
    case ZETIN_TWO_PWM:
      digitalWrite(_pinA, LOW);
      digitalWrite(_pinB, LOW);
      break;
    case ZETIN_DIR_PWM:
      analogWrite(_pinB, 0);
      break;
    default:
      break;
  }
}

inline void ZetinMotor::brake() {
  _speed = 0;
  switch (_type) {
    case ZETIN_IN1_IN2_EN:
      // TB6612: IN1=IN2=H -> short brake / L298N: EN=H, IN1=IN2 -> 급정지
      digitalWrite(_pinA, HIGH);
      digitalWrite(_pinB, HIGH);
      digitalWrite(_pinPwm, HIGH);
      break;
    case ZETIN_TWO_PWM:
      // L9110S, DRV8833: 둘 다 H -> brake
      digitalWrite(_pinA, HIGH);
      digitalWrite(_pinB, HIGH);
      break;
    default:
      stop();
      break;
  }
}

// ---------------- ZetinDrive ----------------

inline void ZetinDrive::begin() {
  beginTB6612(ZETIN_PIN_L_IN1, ZETIN_PIN_L_IN2, ZETIN_PIN_L_PWM,
              ZETIN_PIN_R_IN1, ZETIN_PIN_R_IN2, ZETIN_PIN_R_PWM,
              ZETIN_PIN_STBY);
}

inline void ZetinDrive::beginTB6612(uint8_t ain1, uint8_t ain2, uint8_t pwma,
                             uint8_t bin1, uint8_t bin2, uint8_t pwmb,
                             uint8_t stby) {
  // 핀 설정 동안 모터가 튀지 않도록 STBY를 먼저 LOW로 둔다
  _stbyPin = stby;
  if (_stbyPin != ZETIN_NO_PIN) {
    pinMode(_stbyPin, OUTPUT);
    digitalWrite(_stbyPin, LOW);
  }
  left.begin(ZETIN_IN1_IN2_EN, ain1, ain2, pwma);
  right.begin(ZETIN_IN1_IN2_EN, bin1, bin2, pwmb);
  if (_stbyPin != ZETIN_NO_PIN) {
    digitalWrite(_stbyPin, HIGH);
  }
}

inline void ZetinDrive::setMotors(int leftPercent, int rightPercent) {
  left.setSpeed(leftPercent);
  right.setSpeed(rightPercent);
}

inline void ZetinDrive::forward(int speed) {
  speed = zetinClamp(speed, 0, 100);
  setMotors(speed, speed);
}

inline void ZetinDrive::backward(int speed) {
  speed = zetinClamp(speed, 0, 100);
  setMotors(-speed, -speed);
}

inline void ZetinDrive::turnLeft(int speed) {
  speed = zetinClamp(speed, 0, 100);
  setMotors(-speed, speed);
}

inline void ZetinDrive::turnRight(int speed) {
  speed = zetinClamp(speed, 0, 100);
  setMotors(speed, -speed);
}

inline void ZetinDrive::move(uint8_t direction, int speed) {
  switch (direction) {
    case ZETIN_FORWARD:    forward(speed);   break;
    case ZETIN_BACKWARD:   backward(speed);  break;
    case ZETIN_TURN_LEFT:  turnLeft(speed);  break;
    case ZETIN_TURN_RIGHT: turnRight(speed); break;
    default:               stop();           break;
  }
}

inline void ZetinDrive::moveFor(uint8_t direction, int speed, unsigned long ms) {
  move(direction, speed);
  delay(ms);
  stop();
}

inline void ZetinDrive::stop() {
  left.stop();
  right.stop();
}

inline void ZetinDrive::brake() {
  left.brake();
  right.brake();
}

#endif
