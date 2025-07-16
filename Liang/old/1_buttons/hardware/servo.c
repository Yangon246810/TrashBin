#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "gpio.h"


void Servo_SetAngle1(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_1,Angle / 180 * 2000 + 500);
}


void Servo_SetAngle2(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim4,TIM_CHANNEL_2,Angle / 180 * 2000 + 500);
}


void close_the_door(void)
{
	
	Servo_SetAngle1(75);
	
}

void open_the_door(void)
{
	Servo_SetAngle1(40);
}