#ifndef __sound_H__
#define __sound_H__
#include "main.h"
#include "low_fliter.h"

#define MAX_SOUND_DISTANCE		50
//×Ø--ºÚ
//ºÚ--°×
//°×--»Ò
//
extern uint16_t msHcCount;
extern float distance_Real;

void OpenTimerForHc(void);
void CloseTimerForHc(void);
uint16_t GetEchoTimer(void);
extern uint16_t echoflag1;
extern uint16_t echoflag2;
extern uint16_t echoflag3;
extern uint16_t echoflag4;
void sound_distense_get(void);
uint16_t Hcsr04GetLength_1(void );
float Hcsr04GetLength_2(void );
float Hcsr04GetLength_3(void );
float Hcsr04GetLength_4(void );
extern filter_t sound_filter;

#endif
