#ifndef __TASK_H__
#define __TASK_H__
#include "main.h"
#include "dutsbin.h"

extern uint16_t laser_distence;
extern int warnning;
extern char garbage;
extern Queue rabbish;

void task_run(void);
void task_motor(void);
void task_sound(void);
void task_uart(void);
void task_oled(void);
void task_vision(void);
void task_laser(void);

#endif
