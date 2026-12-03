#pragma once
#include "Arduino.h"
// fake TCS34725 register file
struct TwoWire {
  bool present = true; uint8_t regs[0x20] = {0}; uint8_t ptr = 0; int txn = 0; uint8_t wbuf[4]; int rpos = 0, ravail = 0;
  void begin(){}
  void beginTransmission(uint8_t){ txn = 0; }
  size_t write(uint8_t v){ wbuf[txn++ & 3] = v; return 1; }
  uint8_t endTransmission(){ if(!present) return 2; ptr = wbuf[0] & 0x1F; if (txn==2) regs[ptr]=wbuf[1]; return 0; }
  uint8_t requestFrom(uint8_t, uint8_t n){ if(!present) return 0; rpos = ptr; ravail = n; return n; }
  int read(){ ravail--; return regs[rpos++]; }
};
extern TwoWire Wire;
