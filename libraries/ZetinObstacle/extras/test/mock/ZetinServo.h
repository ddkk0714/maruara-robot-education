// 테스트용 가짜 서보: 모터가 도는 중에 움직이면 위반으로 기록
#pragma once
#include <string>
#include <vector>
extern std::vector<std::string> g_log; extern int g_moving; extern int g_violations;
struct ZetinServo {
  bool r=false; int lo=0, hi=180, home=90;
  bool begin(float a,float b,float h){ r=true; lo=a; hi=b; home=h; g_log.push_back("servo.begin"+std::to_string(lo)+"-"+std::to_string(hi)); return true; }
  bool moveTo(float a){ if(g_moving) g_violations++; if(a<lo)a=lo; if(a>hi)a=hi; g_log.push_back("servo"+std::to_string((int)a)); return true; }
  bool ready() const { return r; }
};
inline ZetinServo& zetinServo(){ static ZetinServo s; return s; }
