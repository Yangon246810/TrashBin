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
#include "stm32f4xx_it.h"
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
uint8_t first_state=0;//这个用来测试只要执行一次的动作的标志位
void my_delay_task(uint16_t t);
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

//这个周期慢一点
void task_vision(void)
{
		
	
	
 
//	motor_speed_test(huarts[3]);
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

//延时大概10ms
void my_delay_task(uint16_t t)
{
	HAL_TIM_Base_Stop_IT(&htim11);
	
	int i=214748*t;
			while(i)
			{i--;}
	HAL_TIM_Base_Start_IT(&htim11);
}
