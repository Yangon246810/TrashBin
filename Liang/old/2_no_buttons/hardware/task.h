#ifndef __TASK_H__
#define __TASK_H__
#include "main.h"

extern int now_mode;
extern int full;																														// 满载标志位
extern int putter_count;																										// 用来计算推杆的运行时间的
extern int issend;
extern float laser_distence;
extern int now;
extern int det_cnt;
extern int det_state;
extern int reverse_flag;
extern int motor_wait_state;
extern int msecond;
extern int second;
extern int minute;
extern uint16_t min_laser_distence;
void task_run(void);
void task_sound(void);
void task_uart(void);
void task_oled(void);
void task_vision(void);
void task_laser(void);

#endif
