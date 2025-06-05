#ifndef __TASK_H__
#define __TASK_H__
#include "main.h"
#include "vision.h"

extern int full;																														// 满载标志位
extern int putter_count;																										// 用来计算推杆的运行时间的
extern int issend;
extern float laser_distence;
extern int now;

void task_run(void);
void task_sound(void);
void task_uart(void);
void task_oled(void);
void task_vision(void);
void task_laser(void);
void my_delay_task(uint16_t t);
#endif
