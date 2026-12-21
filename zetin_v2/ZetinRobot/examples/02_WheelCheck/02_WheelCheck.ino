/*
 * 02_WheelCheck — 바퀴 설정 찾기 (배터리 ON, 바퀴를 바닥에서 띄운다)
 *
 * 로봇 뒤에 서서(센서 쪽이 앞) 본다. 시리얼 모니터 9600, 아무 글자나 전송하면 다음 단계.
 *   [1] "왼쪽 바퀴 앞으로" 명령 → 실제로 어느 바퀴가, 어느 방향으로 도는지 본다
 *   [2] "오른쪽 바퀴 앞으로" 명령 → 같은 방법
 *   [3] "앞으로 30%" → 두 바퀴 속도가 비슷한지 본다 (직진 맞추기 참고)
 *
 * 결과에 따라 mBlock "⚙ 바퀴 설정" 블록(또는 아래 WHEEL_* 값)을 정한다.
 *   [1]에서 오른쪽 바퀴가 돈다           → 좌우 [바꾸기]
 *   (좌우를 바꾼 뒤) 왼쪽 바퀴가 뒤로 돈다 → 왼쪽 [뒤집기]
 *   (좌우를 바꾼 뒤) 오른쪽 바퀴가 뒤로 돈다 → 오른쪽 [뒤집기]
 * 값을 바꿔 다시 올리고 [1][2]가 모두 "그 바퀴가 앞으로"가 될 때까지 반복한다.
 */
#include <ZetinRobot.h>

#define WHEEL_SWAP      0   // 1이면 좌우 바꾸기
#define WHEEL_INV_LEFT  0   // 1이면 왼쪽 방향 뒤집기
#define WHEEL_INV_RIGHT 0   // 1이면 오른쪽 방향 뒤집기

void waitKey(const __FlashStringHelper* msg) {
  Serial.println();
  Serial.println(msg);
  Serial.println(F("  → 보고 나서 아무 글자나 전송"));
  while (Serial.available()) Serial.read();
  while (!Serial.available()) {}
  delay(30);
  while (Serial.available()) Serial.read();
  zr_stop();
  delay(400);
}

void setup() {
  Serial.begin(9600);
  zr_begin();
  zr_setWheelConfig(WHEEL_SWAP, WHEEL_INV_LEFT, WHEEL_INV_RIGHT);
  Serial.println(F("===== 바퀴 설정 찾기 ====="));
  Serial.print(F("지금 설정: 좌우 바꾸기=")); Serial.print(WHEEL_SWAP);
  Serial.print(F(" 왼쪽 뒤집기=")); Serial.print(WHEEL_INV_LEFT);
  Serial.print(F(" 오른쪽 뒤집기=")); Serial.println(WHEEL_INV_RIGHT);
  Serial.println(F("배터리 ON, 바퀴를 띄우고, 로봇 뒤에 서서 보세요. 아무 글자나 전송하면 시작"));
  while (!Serial.available()) {}
  delay(30);
  while (Serial.available()) Serial.read();
}

void loop() {
  zr_wheel(ZR_LEFT, ZR_FORWARD, 40);
  waitKey(F("[1] 왼쪽 바퀴 앞으로 40%. 실제로 어느 바퀴가 어느 방향으로 도나요?"));
  zr_wheel(ZR_RIGHT, ZR_FORWARD, 40);
  waitKey(F("[2] 오른쪽 바퀴 앞으로 40%. 실제로 어느 바퀴가 어느 방향으로 도나요?"));
  zr_drive(ZR_FORWARD, 30);
  waitKey(F("[3] 앞으로 30%. 두 바퀴가 모두 앞으로, 비슷한 속도로 도나요?"));
  Serial.println(F("----- 처음부터 다시 -----"));
}
