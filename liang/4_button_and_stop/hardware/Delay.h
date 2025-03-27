#ifndef __DELAY_H
#define __DELAY_H
#include "main.h"

void Delay_Init(void);

uint32_t millis(void)  ; //毫秒级运行定时器
uint32_t micros(void)  ; //微秒级运行定时器 


void delay_ms(uint32_t ms) ; //毫秒级延时函数 
void delay_us(uint32_t us) ; //毫秒级延时函数 


#endif
