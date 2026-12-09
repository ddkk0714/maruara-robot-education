#pragma once
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#define A0 14
#define A1 15
#define INPUT 0
#define OUTPUT 1
#define LOW 0
#define HIGH 1
#define constrain(a,lo,hi) ((a)<(lo)?(lo):((a)>(hi)?(hi):(a)))
extern int g_analog[20]; extern unsigned long g_ms; extern unsigned long g_pulse;
void sim_tick(unsigned long ms);
inline void pinMode(uint8_t, uint8_t){}
inline void digitalWrite(uint8_t, uint8_t){}
inline int analogRead(uint8_t p){ return g_analog[p]; }
inline unsigned long millis(){ return g_ms; }
inline void delay(unsigned long d){ sim_tick(d); }
inline void delayMicroseconds(unsigned int){}
inline unsigned long pulseIn(uint8_t, uint8_t, unsigned long timeout){ return g_pulse > timeout ? 0 : g_pulse; }
