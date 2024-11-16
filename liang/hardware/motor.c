#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "usart.h"

//µç»ú£º
//A5-----TIM2_CH1
//A6-----TIM3_CH1
//A7-----TIM3_CH2
					

void motor_setspeed1(uint16_t speed)
{
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_1);
	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_1,speed);
}

void motor_setspeed2(uint16_t speed)
{
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,speed);
}

void motor_setspeed3(uint16_t speed)
{
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_2);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,speed);
}

void motor_stop1(void)
{
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);
	
}

void motor_stop2(void)
{
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	
}

void motor_stop3(void)
{
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
	
}

void motor_setangle(angle)
{
	
	
	
	
	HAL_UART_Transmit(&huart1, (uint8_t *)"f", 2, HAL_MAX_DELAY);
}
