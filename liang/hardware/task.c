#include "main.h"
#include "servo.h"
#include "motor.h"
#include "oled.h"
#include "sound.h"
#include "usart.h"
#include <stdio.h>
#include "control.h"
#include "tim.h"

//引脚选择
//超声波：
//A0-----TIM5_CH1,echo
//A1-----TIM5_CH2,echo
//A2-----TIM5_CH3,echo
//A3-----TIM5_CH4,echo
//A8-----trig1
//C7-----trig2
//C8-----trig3
//C9-----trig4
//舵机（电机）：
//B7-----TIM4_CH1
//B6-----TIM4_CH2
//电机：
//A5-----TIM2_CH1
//A6-----TIM3_CH1
//A7-----TIM3_CH2			
//串口：
//A9-----USART1_TX
//A10----USART1_RX
//A12----USART6_RX
//C6-----USART6_TX
//oled
//B8-----SDA
//B9-----SCL
//继电器触发
//B2----IN
uint16_t distance1 =0;
uint16_t distance2 =0;
uint16_t distance3 =0;
uint16_t distance4 =0;

void task_run(void)
{
	
//	HAL_UART_Transmit(&huart1, (uint8_t *)"timeout\n", 8, HAL_MAX_DELAY);
//	HAL_Delay(10);
//	HAL_UART_Transmit(&huart1, (uint8_t *)"iny\n", 4, HAL_MAX_DELAY);
//	HAL_Delay(10);
	
//	HAL_UART_Transmit_DMA(&huart1,(uint8_t *)"we",3);//发送收到的数据
//	OLED_ShowNum(2,2,distance,3);

}


void task_motor(void)
{
	
	motor_setspeed1(500);
	motor_setspeed2(500);
	motor_setspeed3(500);
	
}


void task_sound(void)
{
	distance1 = Hcsr04GetLength_1();
//	if(distance1>1&&distance1<5)
//	{HAL_UART_Transmit(&huart1, (uint8_t *)"distance>1\n", 12, HAL_MAX_DELAY);}
//	else if(distance1>5&&distance1<10)
//	{HAL_UART_Transmit(&huart1, (uint8_t *)"distance>5\n", 12, HAL_MAX_DELAY);}
//	else if(distance1>10&&distance1<20)
//	{HAL_UART_Transmit(&huart1, (uint8_t *)"distance>10\n", 13, HAL_MAX_DELAY);}
//	else
//	{HAL_UART_Transmit(&huart1, (uint8_t *)"distance<1\n", 12, HAL_MAX_DELAY);}	
	
	
}

void task_uart(void)
{

	Vofa_data(distance1,1, 2, 6,0, 0);
}

void task_oled(void)
{
	

}

void task_vision(void)
{
	

}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	
	
	 if(TIM9 == htim->Instance)
		{TaskRemarks();
		__HAL_TIM_CLEAR_IT(htim, TIM_IT_UPDATE);
	
		
		}
		
}
