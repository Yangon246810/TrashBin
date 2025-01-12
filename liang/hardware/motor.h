#ifndef __motor_H__
#define __motor_H__
#include "main.h"

void motor_setspeed1(uint16_t speed,uint16_t arr);
void motor_setspeed2(uint16_t speed,uint16_t arr);
void motor_setspeed3(uint16_t speed);
void motor_stop1(void);
void motor_stop2(void);
void motor_enable(void);
void motor_setangle(double angle);
void motor_buttom_test(void);
#endif
