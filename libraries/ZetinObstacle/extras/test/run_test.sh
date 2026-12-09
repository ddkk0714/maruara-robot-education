#!/bin/sh
# PC에서 장애물 블록 로직 테스트 (아두이노 없이). 저장소 어디서 실행해도 됨.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../../.." && pwd)
TMP=$(mktemp -d)
cp "$HERE/../../src/ZetinObstacle.h" "$TMP/"
for f in ZetinSensorsMB.h ZetinSensors.h ZLineSensor.h ZUltrasonic.h ZColorSensor.h ZetinPins.h; do
  cp "$REPO/mission/arduino_backup/mission_full/src/$f" "$TMP/"
done
cp "$HERE/mock/ZetinMotor.h" "$HERE/mock/ZetinServo.h" "$TMP/"   # 가짜 모터·서보로 대체
g++ -std=c++11 -I"$HERE/mock" -I"$TMP" "$HERE/test.cpp" -o "$TMP/t"
"$TMP/t"
