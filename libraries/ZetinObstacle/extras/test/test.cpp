// 장애물 블록 로직 테스트 (PC, 아두이노 없이): sh extras/test/run_test.sh
#include "Arduino.h"
#include "ZetinObstacle.h"
#include <string>
#include <vector>
int g_analog[20]; unsigned long g_ms=0; unsigned long g_pulse=0; TwoWire Wire;
std::vector<std::string> g_log; int g_moving=0; int g_violations=0;
long g_lineAt = -1;               // 이 시각(ms) 이후로 왼쪽 IR이 검정
void sim_tick(unsigned long ms){ g_ms += ms; if(g_lineAt>=0 && (long)g_ms>=g_lineAt){ g_analog[A0]=800; } }
int fails=0;
#define CHECK(c,msg) do{ if(!(c)){printf("FAIL: %s (line %d)\n",msg,__LINE__);fails++;} else printf("ok  : %s\n",msg);}while(0)
std::string joined(){ std::string s; for(auto&x:g_log){ s+=x+" "; } return s; }
void reset(){ g_log.clear(); g_moving=0; g_violations=0; g_lineAt=-1; g_analog[A0]=30; g_analog[A1]=30; }
int main(){
  ZetinDrive drive;
  // 감지
  reset(); g_pulse=58*12; g_ms+=100; CHECK(zo_obstacleWithin(15)==1, "감지: 12cm → 15cm 안 장애물");
  g_pulse=0; g_ms+=100; zs_distanceCm(); g_ms+=100; CHECK(zo_obstacleWithin(15)==0, "감지: 반사 없음 → 장애물 아님");
  // 밀어내기
  reset(); unsigned long t=g_ms; zo_push(drive,1);
  CHECK(joined()=="fwd30 stop " && g_ms-t==1000, "밀어내기: 30%로 1초 전진 후 정지");
  reset(); t=g_ms; zo_push(drive,-5); CHECK(g_ms==t, "밀어내기: 음수 시간은 기다리지 않음");
  reset(); t=g_ms; zo_push(drive,99); CHECK(g_ms-t==10000, "밀어내기: 최대 10초로 제한");
  // 로봇 팔
  reset(); drive.forward(30); zo_armSweep(drive);
  CHECK(g_violations==0, "팔: 주행 중 호출해도 먼저 멈추고 서보 동작(동시 구동 없음)");
  CHECK(joined().find("servo.begin90-170")!=std::string::npos && joined().find("servo170")!=std::string::npos && joined().find("servo90")!=std::string::npos, "팔: 90~170 범위로 켜고 170 내렸다 90 올림");
  reset(); zo_setArm(70,170); CHECK(joined().find("servo.begin70-170")!=std::string::npos, "팔 설정: 켜진 서보 범위 재설정");
  reset(); zo_setArm(-20, 300); CHECK(zo_cfg().armHome==0 && zo_cfg().armSweep==180, "팔 설정: 0~180도로 제한");
  zo_setArm(90,170);
  // 선 찾기
  reset(); g_lineAt = g_ms+500; t=g_ms; int f=zo_findLine(drive,3);
  CHECK(f==1 && g_ms-t>=500 && g_ms-t<600 && g_log.back()=="stop", "선 찾기: 0.5초 뒤 선 발견 → 멈춤");
  reset(); t=g_ms; f=zo_findLine(drive,2); CHECK(f==0 && g_ms-t>=2000 && g_ms-t<2100, "선 찾기: 못 찾으면 최대 시간 후 멈춤(무한 대기 없음)");
  // 검은 선 따라가기 (A0=왼쪽, 800=검정, 30=흰색)
  reset(); zo_followLine(drive); CHECK(joined()=="fwd30 ", "선 따라가기: 둘 다 흰색 → 앞으로");
  reset(); g_analog[A0]=800; zo_followLine(drive); CHECK(joined()=="M15,30 ", "선 따라가기: 왼쪽이 검정 → 왼쪽으로");
  reset(); g_analog[A1]=800; zo_followLine(drive); CHECK(joined()=="M30,15 ", "선 따라가기: 오른쪽이 검정 → 오른쪽으로");
  reset(); g_analog[A0]=800; g_analog[A1]=800; zo_followLine(drive); CHECK(joined()=="fwd30 ", "선 따라가기: 둘 다 검정 → 앞으로");
  reset(); unsigned long t0=g_ms; zo_followLine(drive); CHECK(g_ms==t0, "선 따라가기: 기다리지 않음(반복 안에서 감지가 늦지 않음)");
  // 피해 가기
  reset(); g_lineAt = g_ms + 400+800+400+1200+400+300; zo_detour(drive, ZO_RIGHT);
  CHECK(joined()=="stop R45 stop fwd30 stop L45 stop fwd30 stop L45 stop fwd30 stop R45 stop stop ", "피해 가기(오른쪽): 오른쪽→직진→왼쪽→지나가기→왼쪽→선 찾기→오른쪽 정렬");
  reset(); g_lineAt = g_ms + 400+800+400+1200+400+300; zo_detour(drive, ZO_LEFT);
  CHECK(joined()=="stop L45 stop fwd30 stop R45 stop fwd30 stop R45 stop fwd30 stop L45 stop stop ", "피해 가기(왼쪽): 좌우가 정확히 반대");
  reset(); int ok=zo_detour(drive, ZO_RIGHT); CHECK(ok==0 && g_log.back()=="stop", "피해 가기: 선을 못 찾으면 정렬 없이 멈춤");
  // 사라질 때까지 기다리기
  reset(); g_pulse=58*10; for(int i=0;i<3;i++){ g_ms+=30; zs_distanceCm(); } t=g_ms; int c=zo_waitUntilClear(drive,20,2);
  CHECK(c==0 && g_ms-t>=2000 && g_ms-t<2200 && g_log.front()=="stop", "기다리기: 계속 막혀 있으면 멈춘 채 최대 2초 후 0");
  reset(); g_pulse=58*50; for(int i=0;i<3;i++){ g_ms+=30; zs_distanceCm(); } c=zo_waitUntilClear(drive,20,5); CHECK(c==1, "기다리기: 50cm면 바로 1");
  // 설정
  zo_setSpeed(150,-3); CHECK(zo_cfg().turnSpeed==100 && zo_cfg().driveSpeed==0, "속도 설정: 0~100%로 제한");
  printf("\n%s (%d fail)\n", fails? "SOME FAILED":"ALL PASSED", fails); return fails;
}
