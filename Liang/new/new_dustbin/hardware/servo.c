#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "gpio.h"

uint8_t square;// 垃圾面积
uint8_t direction; //夹爪方向

//A0
void Servo_SetAngle1(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_1,Angle / 180 * 2000 + 500);
}

//A1
void Servo_SetAngle2(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_2,Angle / 180 * 2000 + 500);
}


//B10
void Servo_SetAngle3(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3,Angle / 180 * 2000 + 500);
}

//B11
void Servo_SetAngle4(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_4,Angle / 180 * 2000 + 500);
}
