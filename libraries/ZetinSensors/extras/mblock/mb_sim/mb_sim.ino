// 실행 방법: 이 폴더에 src/ 를 만들고 라이브러리 src/*.h 를 복사한 뒤 Arduino IDE로 컴파일 (mBlock 폴더 구조 흉내)
// mBlock이 생성하는 코드 형태 흉내 (include 필드: <Wire.h>, "src/ZetinSensorsMB.h")
#include <Arduino.h>
#include <Wire.h>
#include "src/ZetinSensorsMB.h"
float distance = 0;
void _loop(){}
void setup(){
  zs_irSetThreshold(480);
  while(1) {
    distance = zs_distanceCm();
    if (zs_colorIs(1)) { } else if (zs_irIsBlack(0) && !zs_irIsBlack(1)) { } 
    if (zs_obstacleWithin(distance)) {}
    zs_colorSetThreshold(1, 50.0);
    _loop();
  }
}
void loop(){ _loop(); }
