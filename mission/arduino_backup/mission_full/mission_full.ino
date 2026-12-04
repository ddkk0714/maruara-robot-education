// ZETIN 전체 미션 정답 코드 (mission_full.mblock 과 같은 동작)
// mBlock이 안 될 때 Arduino IDE로 테스트하는 백업용.
// Arduino 컴파일러가 한글 이름을 못 읽어서 변수·내 블록 이름을 영어로 쓰고, 옆 주석에 한글 이름을 적었다.

#include <Arduino.h>
#include <Wire.h>
#include "src/ZetinMotor.h"
#include "src/ZetinSensorsMB.h"
#include "src/ZetinServo.h"

float left_threshold = 0;  // 왼쪽기준값
float right_threshold = 0;  // 오른쪽기준값
float right_value = 0;  // 오른쪽값
float distance_cm = 0;  // 거리
float signal_wait = 0;  // 신호대기
float handled = 0;  // 대응완료
float error_stop = 0;  // 오류정지
float obstacle_mode = 0;  // 장애물방식
ZetinDrive drive;

void setup_all();  // 내 블록: 처음 설정
void read_sensors();  // 내 블록: 센서 읽기
void check_light();  // 내 블록: 신호등 확인
void line_trace();  // 내 블록: 라인트레이싱
void handle_obstacle();  // 내 블록: 장애물 대응
void push_obstacle();  // 내 블록: 밀개
void servo_arm();  // 내 블록: 서보 팔
void detour();  // 내 블록: 피해 가기

void _loop() {
}

void _delay(float seconds) {
  long endTime = millis() + seconds * 1000;
  while(millis() < endTime) _loop();
}

// 내 블록: 처음 설정
void setup_all() {
  left_threshold = 500;
  right_threshold = 500;
  obstacle_mode = 2;
  signal_wait = 0;
  handled = 0;
  error_stop = 0;
  drive.stop();
  zetinServo().begin(0, 180, 90);
}

// 내 블록: 센서 읽기
void read_sensors() {
  if((zs_distanceCm() > 20)){
    handled = 0;
  }
}

// 내 블록: 신호등 확인
void check_light() {
  if(zs_colorIs(1)){
    signal_wait = 1;
  }
  if(zs_colorIs(2)){
    signal_wait = 0;
  }
}

// 내 블록: 라인트레이싱
void line_trace() {
  if((zs_irValue(0) > left_threshold)){
    if((zs_irValue(1) > right_threshold)){
      drive.leftMotor(0, 30);
      drive.rightMotor(0, 30);
    }else{
      drive.leftMotor(0, 15);
      drive.rightMotor(0, 30);
    }
  }else{
    if((zs_irValue(1) > right_threshold)){
      drive.leftMotor(0, 30);
      drive.rightMotor(0, 15);
    }else{
      drive.stop();
    }
  }
}

// 내 블록: 장애물 대응
void handle_obstacle() {
  drive.stop();
  if((obstacle_mode == 1)){
    push_obstacle();
  }else{
    if((obstacle_mode == 2)){
      servo_arm();
    }else{
      detour();
    }
  }
  handled = 1;
}

// 내 블록: 밀개
void push_obstacle() {
  drive.leftMotor(0, 30);
  drive.rightMotor(0, 30);
  _delay(1);
  drive.stop();
}

// 내 블록: 서보 팔
void servo_arm() {
  zetinServo().moveTo(0);
  _delay(0.7);
  zetinServo().reset();
  _delay(0.7);
}

// 내 블록: 피해 가기
void detour() {
  drive.leftMotor(0, 45);
  drive.rightMotor(1, 45);
  _delay(0.4);
  drive.leftMotor(0, 30);
  drive.rightMotor(0, 30);
  _delay(0.8);
  drive.leftMotor(1, 45);
  drive.rightMotor(0, 45);
  _delay(0.4);
  drive.leftMotor(0, 30);
  drive.rightMotor(0, 30);
  _delay(1.2);
  drive.leftMotor(1, 45);
  drive.rightMotor(0, 45);
  _delay(0.4);
  while(!(((zs_irValue(0) > left_threshold) || (zs_irValue(1) > right_threshold)))) {
    drive.leftMotor(0, 30);
    drive.rightMotor(0, 30);
    _loop();
  }
  drive.leftMotor(0, 45);
  drive.rightMotor(1, 45);
  _delay(0.4);
  drive.stop();
}

void setup() {
  drive.begin();
  setup_all();
  while(1) {
    read_sensors();
    check_light();
    if((((error_stop == 1) || (signal_wait == 1)) || (handled == 1))){
      drive.stop();
    }else{
      if((zs_distanceCm() < 15)){
        handle_obstacle();
      }else{
        line_trace();
      }
    }
    _delay(0.02);
    _loop();
  }
}

void loop() {
  _loop();
}
