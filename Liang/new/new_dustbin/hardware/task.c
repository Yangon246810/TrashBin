#include "main.h"
#include "servo.h"
#include "motor.h"
#include "usart.h"
#include <stdio.h>
#include "control.h"
#include "tim.h"
#include <stdbool.h>
#include "laser.h"
#include "init.h"
#include "period.h"
#include "delay.h"
// 引脚选择

// 舵机（电机）：
// A0-----TIM2_CH1
// A1-----TIM2_CH2
// B10-----TIM2_CH3
// B11-----TIM2_CH4


// 串口：
// A9-----USART1_TX，视觉用
// A10----USART1_RX，视觉用

// A2-----USART2_TX,舵机用
// A3-----USART2_RX,舵机用

// C6-----USART6_TX，电机用
// C7----USART6_RX，电机用

// D8-----USART3_TX，电机用
// D9----USART3_RX，电机用

// C12-----UART5_TX，调试用
// D2----UART5_RX，调试用


// 关机信号----A4

// 压缩杆
// B2----AIN1
// B1---AIN2

// 激光iic
// B13---SCL(蓝色)
// B10---SDA(绿色)


float laser_distence=300;
#define   putter_period					5//20																		// 推杆运行时间，单位为秒


//正常跑的
void task_run(void)																									
{
	
}


// 满载发m，解除满载发u
void task_sound(void)
{
	
	
	
}

//调试用串口
void task_uart(void)
{
	
	
}

//压缩
void task_oled(void)
{
	
	
}

void task_vision(void)
{
		
	
	
}

//满载检测
void task_laser(void)
{
	
	
}



void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	
	 if(TIM11 == htim->Instance)
		{
			TaskRemarks();			
		
		__HAL_TIM_CLEAR_IT(&htim11, TIM_IT_UPDATE);
		}
}
