#ifndef __SERVO_H__
#define __SERVO_H__

#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "gpio.h"
#include <string.h>
#include "usart.h"
#include <stdio.h>
#include "stm32f4xx_it.h"
#include "task.h"
void Servo_SetAngle1(float Angle);
void Servo_SetAngle2(float Angle);
void Servo_SetAngle3(float Angle);
void Servo_SetAngle4(float Angle);
void Bus_Servo_Set_Angle(uint8_t addr,uint16_t pwm,uint16_t	time);
int Bus_Servo_Read_Angle(uint8_t id);
#endif
