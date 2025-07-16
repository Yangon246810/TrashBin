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
int now_rubbish=0;
//正常跑的
void task_run(void)																									
{
		
		if(packet_count>0)																															// 有垃圾要处理了
		{		
			
				now_pack = &task_runners[now_rubbish];
				if(now_pack->step==0)																												//表示这里没有垃圾，即垃圾已经处理完成
				{
					
					now_rubbish=0;
					packet_count=0;
					Send_Feedback(huarts[1], 1);
					return;
				}
				
				if(now_pack->pkt->finish==0)//还没有处理这个包
				{
					if(now_pack->state ==TASK_IDLE)
					{
						now_pack->state=TASK_START;
						
					}
					 switch (now_pack->pkt->action)			//判定动作
					{
						case ACTION_THROW:action_throw();break;// 控制云台旋转到指定分类区域
						case ACTION_GRAB: break;//夹取
						case ACTION_PUSH: break;//推
						default:break;
					}
				
			   }
				else												//这个包已经处理完了
					{now_rubbish++;}					//处理下一个包
		}
}


// 满载发m，解除满载发u
void task_sound(void)
{
	
	
	
}

//调试用串口
void task_uart(void)
{
	
//	Bus_Servo_Set_Angle(1,1200,1000);
//	Bus_Servo_Set_Angle(2,650,1000);
//	Bus_Servo_Set_Angle(0,600,1000);
}

//压缩
void task_oled(void)
{
//	Bus_Servo_Read_Angle(0);
//	usart_sendstring(&huart1,"angle0=");
//	send_num(&huart1,angle_0);
	if(now_read_angle==0)
	{
	Bus_Servo_Read_Angle(0);
	}
	else if (now_read_angle==1)
	{Bus_Servo_Read_Angle(1);}
	else if (now_read_angle==2)
	{Bus_Servo_Read_Angle(2);}
}

//这个周期慢一点
void task_vision(void)
{
		
//	Send_Feedback(huarts[1], 0);
//	motor_speed_test(huarts[6],0x02);
	
	//1是丝杆顺时针转
	motor_set_point(huarts[3],1,250,1500,0,0,1);
	
//	motor_speed_test(huarts[3],2);
//	motor_speed_test(huarts[3],1);
}

//满载检测
void task_laser(void)
{
	for(int i=0;i<200;i++)
		{
		my_delay_task(1);
		}
		motor_set_point(huarts[3],1,750,66000,0,0,3);//打开
		for(int i=0;i<200;i++)
		{
		my_delay_task(1);
		}
		motor_set_point(huarts[3],0,750,66000,0,0,3);//合上
		for(int i=0;i<200;i++)
		{
		my_delay_task(1);
		}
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
