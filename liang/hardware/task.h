#ifndef __TASK_H__
#define __TASK_H__
#include "main.h"

extern int now_mode;


extern uint16_t laser_distence;
extern int now;
void task_run(void);
void task_normal(void);
void task_waining(void);
void task_motor(void);
void task_sound(void);
void task_uart(void);
void task_oled(void);
void task_vision(void);
void task_laser(void);

#endif
