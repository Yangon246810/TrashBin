#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"

//µç»ú£º
//A5-----TIM2_CH1
//A6-----TIM3_CH1
//A7-----TIM3_CH2
//B13----dir1						
//B14----dir2							
//B15----dir3						



void motor_setspeed1(uint16_t speed)
{
	
	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_1,speed);
}

void motor_setspeed2(uint16_t speed)
{
	
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,speed);
}

void motor_setspeed3(uint16_t speed)
{
	
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,speed);
}