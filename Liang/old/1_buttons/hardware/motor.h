#ifndef __motor_H__
#define __motor_H__
#include "main.h"

void motor_setspeed1(uint16_t speed,uint16_t arr,int dir);
void motor_setspeed2(uint16_t speed,uint32_t arr,int dir);
void motor_setspeed3(uint16_t speed);
void motor_stop1(void);
void motor_stop2(void);
void motor_enable(void);
void motor_setangle(double angle);
void motor_setangle_relatively(int now,int next);
void motor_buttom_test(void);
void buttom_motor_set_angle(int angletype);
uint8_t wait_motor_arrive(int time,int second);
void set_val();
void send_stop_command();
#endif
