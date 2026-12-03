#include "ZetinSensorsMB.h"
int g_analog[20]; unsigned long g_ms = 0; unsigned long g_pulse = 0; TwoWire Wire;
int fails = 0;
#define CHECK(c, msg) do{ if(!(c)){ printf("FAIL: %s (line %d)\n", msg, __LINE__); fails++; } else printf("ok  : %s\n", msg);}while(0)
void setRGBC(uint16_t c, uint16_t r, uint16_t g, uint16_t b){
  uint8_t* R = Wire.regs; R[0x13]=1; R[0x14]=c&255;R[0x15]=c>>8;R[0x16]=r&255;R[0x17]=r>>8;R[0x18]=g&255;R[0x19]=g>>8;R[0x1A]=b&255;R[0x1B]=b>>8; }
int main(){
  Wire.regs[0x12]=0x44;
  // ---- IR ----
  ZLineSensor L; L.begin(); L.setThreshold(500);
  g_analog[A0]=800; g_analog[A1]=100;
  CHECK(L.state()==ZLineSensor::ONLY_LEFT, "IR: 왼쪽만 검정");
  g_analog[A0]=510;   // 경계(500±20) 안 → 직전값(검정) 유지
  CHECK(L.isBlack(0)==true, "IR: 히스테리시스 구간에서 직전 판별 유지");
  g_analog[A0]=470;   CHECK(L.isBlack(0)==false, "IR: 기준-히스테리시스 아래면 흰색");
  CHECK(L.lastSeen()==ZLineSensor::ONLY_LEFT, "IR: lastSeen 왼쪽 기억");
  g_analog[A0]=100; g_analog[A1]=900; L.state();
  CHECK(L.lastSeen()==ZLineSensor::ONLY_RIGHT, "IR: lastSeen 오른쪽으로 갱신");
  CHECK(L.calibrate(900,880,150,170) && !L.blackIsHigh() && L.threshold(0)==525, "IR: 캘리브레이션(검정이 낮은 모듈) 극성·기준값");
  g_analog[A0]=150; CHECK(L.isBlack(0), "IR: 반전 극성에서 낮은 값=검정");
  CHECK(!L.calibrate(500,500,520,520), "IR: 대비 부족하면 캘리브레이션 실패");
  // ---- Ultrasonic ----
  ZUltrasonic U; U.begin(); U.setMaxDistance(100);
  g_pulse = 58*20; CHECK(U.readCm()==20, "US: 20cm 측정");
  g_ms += 30; g_pulse = 58*90; int d = U.readCm(); CHECK(d==20, "US: 튀는 값 1회는 중간값 필터로 제거");
  g_ms += 5; CHECK(U.readCm()==20, "US: 25ms 이내 재호출은 이전 값");
  g_ms += 30; g_pulse = 0; U.readCm(); g_ms += 30; d = U.readCm();
  CHECK(d==100 && !U.isObstacleWithin(150), "US: 반사 없음 → 최대거리, 장애물 아님(기준이 최대거리보다 커도)");
  g_ms += 30; g_pulse = 58*12; U.readCm(); g_ms+=30; U.readCm(); g_ms+=30;
  CHECK(U.isObstacleWithin(15), "US: 12cm → 15cm 이내 장애물");
  g_pulse = 58*300; U.setMaxDistance(100); g_ms+=30; CHECK(U.readCm()==100, "US: 최대거리 밖 반사는 최대거리로 (타임아웃)");
  // ---- Color ----
  ZColorSensor C; CHECK(C.begin(24), "Color: 연결");
  CHECK(Wire.regs[0x01]==0xF6 && Wire.regs[0x0F]==1 && Wire.regs[0x00]==3, "Color: ATIME 24ms(0xF6), gain 4x, PON|AEN 레지스터");
  setRGBC(3000, 1500, 500, 500); g_ms += 30;
  CHECK(C.rawColor()==ZColorSensor::RED && C.color()==ZColorSensor::NONE, "Color: 빨강 1회 → 즉시는 빨강, 확정은 아직");
  g_ms += 30; CHECK(C.color()==ZColorSensor::RED && C.redPercent()==60, "Color: 2회 연속 → 빨강 확정, R%=60");
  setRGBC(3000, 700, 1300, 1000); g_ms += 30; C.update(); g_ms += 30;
  CHECK(C.color()==ZColorSensor::GREEN, "Color: 초록 확정 (G%=43 ≥ 42)");
  setRGBC(3000, 1000, 1100, 900); g_ms += 30; C.update(); g_ms += 30;
  CHECK(C.color()==ZColorSensor::NONE, "Color: 흰 바닥(G%=37) → 없음");
  setRGBC(10, 6, 2, 2); g_ms += 30; C.update(); g_ms += 30;
  CHECK(C.color()==ZColorSensor::NONE, "Color: 너무 어두우면 없음");
  Wire.present=false; g_ms += 30; CHECK(C.color()==ZColorSensor::NONE && !C.isConnected(), "Color: 센서 빠짐 → 멈추지 않고 없음");
  Wire.present=true; setRGBC(3000,1500,500,500); g_ms += 1100; C.update(); g_ms+=30; C.update(); g_ms+=30;
  CHECK(C.isConnected() && C.color()==ZColorSensor::RED, "Color: 다시 꽂으면 자동 재연결");
  // ---- mBlock facade ----
  g_analog[A0]=900; g_analog[A1]=900; zs_irSetThreshold(500); zs_irSetBlackIsHigh(1);
  CHECK(zs_lineState()==3 && zs_irIsBlack(ZS_LEFT)==1, "MB: 라인 상태/검정 판별 (자동 초기화)");
  g_ms += 100; CHECK(zs_colorIs(ZS_NONE) || zs_colorIs(ZS_RED), "MB: 컬러 함수 자동 초기화");
  printf("\n%s (%d fail)\n", fails? "SOME FAILED":"ALL PASSED", fails); return fails;
}
