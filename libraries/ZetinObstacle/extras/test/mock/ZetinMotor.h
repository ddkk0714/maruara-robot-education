// 테스트용 가짜 모터: 명령을 기록한다
#pragma once
#include <string>
#include <vector>
extern std::vector<std::string> g_log; extern int g_moving;
struct ZetinDrive {
  void stop(){ g_moving=0; g_log.push_back("stop"); }
  void forward(int s){ g_moving=1; g_log.push_back("fwd"+std::to_string(s)); }
  void turnLeft(int s){ g_moving=1; g_log.push_back("L"+std::to_string(s)); }
  void setMotors(int l,int r){ g_moving=(l||r); g_log.push_back("M"+std::to_string(l)+","+std::to_string(r)); }
  void turnRight(int s){ g_moving=1; g_log.push_back("R"+std::to_string(s)); }
};
