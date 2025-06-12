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

typedef struct {
    float Kp;
    float Ki;
    float Kd;

    float prev_error;
    float integral;

    float output_max;  // Êä³öÏÞ·ù
    float output_min;
} PID_Controller;


extern uint16_t angle_0;
extern uint16_t angle_1;
extern uint16_t angle_2;



void Servo_SetAngle1(float Angle);
void Servo_SetAngle2(float Angle);
void Servo_SetAngle3(float Angle);
void Servo_SetAngle4(float Angle);
void Bus_Servo_Set_Angle(uint8_t addr,uint16_t pwm,uint16_t	time);
void Bus_Servo_Read_Angle(uint8_t id);
void servo_stop(uint8_t id);
void Control_Servo_To_Target(uint8_t id, float target_angle, float current_angle);
#endif
