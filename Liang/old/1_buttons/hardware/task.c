#include "main.h"
#include "servo.h"
#include "motor.h"
#include "oled.h"
#include "sound.h"
#include "usart.h"
#include <stdio.h>
#include "control.h"
#include "tim.h"
#include "dutsbin.h"
#include <stdbool.h>
#include "dutsbin.h"
#include "laser.h"
#include "init.h"
#include "period.h"
#include "delay.h"
#include "fulldetect.h"
#include "color.h"
// 引脚选择
// 超声波：
// A0-----TIM5_CH1,echo
// A8-----trig1

// 舵机（电机）：
// B7-----TIM4_CH1
// B6-----TIM4_CH2

// 电机：
// A5-----TIM2_CH1，motor1
// A6-----TIM3_CH1，motor2
// A7-----TIM3_CH2，motor3
// C9-----A7,A6,B6的方向引脚
// C8-----A5的方向引脚
// B3-----底部方向引脚

// 串口：
// A9-----USART1_TX，视觉用
// A10----USART1_RX，视觉用
// A12----USART6_RX，电机用
// C6-----USART6_TX，电机用
// A2-----USART2_TX,调试供蓝牙模块用
// A3-----USART2_RX,调试供蓝牙模块用

// oled
// B8-----SDA
// B9-----SCL

// 关机信号----A4

// 压缩杆
// B2----AIN1
// B1---AIN2

// 激光iic
// B13---SCL(蓝色)
// B10---SDA(绿色)

// 收到信号，第一个电机停止，一段时间之后再运行
#define   putter_period					5//20																		// 推杆运行时间，单位为秒


int now=0;																														// 记录当前垃圾桶的位置	
int now_mode=0;																													// 记录当前模式

float laser_distence=0;																						// 激光传感器检测的距离
uint16_t min_laser_distence=200;																			// 激光传感器检测到的最小距离，调试用	

uint16_t last_laser_distance;
int full=0;																														// 满载标志位
int putter_count=0;																										// 用来计算推杆的运行时间的

int issend=0;
int reverse_flag=0;																										//反转标志位
int msecond=0;
int second=0;
int minute=0;
int motor_wait_state=0;
// 空闲状态下正常跑的任务
void task_run(void)																										// 串口1收到信号只是将信号入队，对接受数组清空则在这个任务中完成
{
	if(full==1)
	{return;}
//	HAL_UART_Transmit(&huart2, (uint8_t *)"task_run",1, HAL_MAX_DELAY);
	/*
	空闲状态，底部垃圾桶转动，超声波模块依次检测有没有满载
	对应第二个环节：可不经过分类装置直接投入垃圾桶，并且可以选用任何一个垃圾桶
	
	*/
	
	switch(now_mode)
	{
		case 0:StandBy();;break;
		case 1:normal();;break;
		case 2:warning();break;
		case 3:Full_Detect();break;
		default:break;
	}
		
}


// 满载发m，解除满载发u
// 这一大段就是给超声波距离加各种滤波
void task_sound(void)
{
	if(full==1)
	{return;}
//	HAL_UART_Transmit(&huart2, (uint8_t *)"task_sound",1, HAL_MAX_DELAY);
	#if(USE_SOUND)
		if(distance_Real<MAX_SOUND_DISTANCE)														// 进入满载模式,其它所有任务停止
		{
			below_threshold_count++;
			if (below_threshold_count >= SAMPLE_COUNT)
			{
         full=1;putter_count=0;
         below_threshold_count = 0;  // 重置计数器
      }
		}
		else 
		{
       below_threshold_count = 0;  // 如果采样值大于阈值，重置计数器
     }
	#endif
	
	
}

// 这个任务是用串口2发送参数信息
void task_uart(void)
{
//	ReadColor();
//	HAL_UART_Transmit(&huart2, (uint8_t *)"task_uart",1, HAL_MAX_DELAY);
	if(full==1)
	{HAL_UART_Transmit(&huart2, (uint8_t *)"m",1, HAL_MAX_DELAY);return;}
	
	
	Vofa_data(laser_distence, val_green,val_blue,count_red,count_green,count_blue);
// 	HAL_UART_Transmit(&huart1, (uint8_t *)"s",1, HAL_MAX_DELAY);HAL_UART_Transmit(&huart1, (uint8_t *)"s",1, HAL_MAX_DELAY);
	
}

// 这个任务实现电动推杆的功能
void task_oled(void)
{
//	HAL_UART_Transmit(&huart2, (uint8_t *)"task_oled",1, HAL_MAX_DELAY);
	// 检测到满载：tim9停止计时，所有工作停止，压缩机运动，运动完成后再继续工作	
	// 这里要加上把当前垃圾桶移到推杆下方的代码
	// 
	if(full==1)
	{
		putter_count++;
		motor_stop1();																																	// 两个电机都停止工作
		motor_stop2();
		if(putter_count==1)
		{HAL_UART_Transmit(&huart1, (uint8_t *)"m",1, HAL_MAX_DELAY);
			
		
//		motor_setangle_relatively(now,Other);
			while(det==0)																// 如果正在检测满载，说明还要转一次桶的边缘
		{
			
			mydetect();
		
		}
		buttom_motor_set_angle(2);	
		HAL_TIM_Base_Stop_IT(&htim9);																										// 等底部电机转过去																		
//		int i=21474847;
//		i=i*2;
//		while(i)
//		{i--;}
		motor_wait_state=0;
		while(wait_motor_arrive(msecond,second)==0);	
		HAL_TIM_Base_Start_IT(&htim9);
			
		HAL_UART_Transmit(&huart2, (uint8_t *)"m",1, HAL_MAX_DELAY);
		}									// 满载发m
		
//		return;
		if(putter_count<putter_period*1000/task_oled_period)														// 一个伸周期，推杆伸
		{	
			if(putter_count==1)
			{HAL_UART_Transmit(&huart2, (uint8_t *)"shen kai shi \n",sizeof("shen kai shi \n"), HAL_MAX_DELAY);}
			
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_SET);															// 这两句是推杆伸出，改电平即可反过来
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET);
			
			
		}
		else if(putter_count>putter_period*1000/task_oled_period&&putter_count<2*putter_period*1000/task_oled_period)			// 一个缩周期，推杆缩
		{
			if(putter_count==putter_period*1000/task_oled_period+1)
			{HAL_UART_Transmit(&huart2, (uint8_t *)"suo kai shi \n",sizeof("suo kai shi \n"), HAL_MAX_DELAY);}
			
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_RESET);															// 这两句是推杆收缩
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_SET);
		}
		else if(putter_count>2*putter_period*1000/task_oled_period)												// 一个周期结束，推杆停止
		{
			
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_RESET);															// 这两句是推杆不动
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET);
			full=0;																																					// 退出满载模式
			putter_count=0;																																	// 重置计数
			idle_count=0;
			motor_setspeed1(500,19999,0);
			motor_setspeed2(500,59999,1);
			HAL_UART_Transmit(&huart1, (uint8_t *)"u",1, HAL_MAX_DELAY);										// 解除满载发u
			HAL_UART_Transmit(&huart2, (uint8_t *)"over\n",sizeof("over\n"), HAL_MAX_DELAY);
			
			HAL_TIM_Base_Stop_IT(&htim9);																						
			int i=21474847;
			while(i)
			{i--;}
			HAL_TIM_Base_Start_IT(&htim9);	
			detstate=1;
//			motor_setangle(now);
		}
	}

}

// 这里重新启动电机1，并且接收关机信号
void task_vision(void)
{
//	HAL_UART_Transmit(&huart2, (uint8_t *)"vision",1, HAL_MAX_DELAY);	
	if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4)==SET&&second>6)// 关机信号
	{
		
		
//		 HAL_UART_Transmit(&huart1, (uint8_t *)"s",sizeof("s"), HAL_MAX_DELAY);
		 motor_setangle(0);
//		motor_setangle_relatively(now,Recyclable);
		now=Recyclable;
		
		
		
	}
	if(HAL_GPIO_ReadPin(GPIOC,GPIO_PIN_11)==SET)// 测满载信号
	{
		
		 
//		 full=1;//这句代码是按下这个按键，就压缩了
//---------------------------------------------------------------		这三行是按下这个按键，开启满载检测功能
		if(now_mode!=3)
		{
			motor_setangle_relatively(now,Recyclable);
			now=Recyclable;
			now_mode=3;
			first=0;
		}
//---------------------------------------------------------------				
	}	
	else																				// 后期可能要加上不按下按键，回到正常模式
	{
		if(now_mode==3)
		now_mode=0;
		while(det==0)																// 如果正在检测满载，说明还要转一次桶的边缘
		{
			
			mydetect();
		
		}
	
	
	}
}

// 这个任务是激光模块检测距离的
void task_laser(void)
{
//	HAL_UART_Transmit(&huart2, (uint8_t *)"task_laser",1, HAL_MAX_DELAY);
	if(full==1)
	{return;}
	// HAL_UART_Transmit(&huart1, (uint8_t *)"in laser\n",sizeof("in laser\n"), HAL_MAX_DELAY);
	#if(USE_LASER)
	
	HAL_TIM_Base_Stop_IT(&htim9);	
	
	laser_run();
	
	if(laser_distence<min_laser_distence&&laser_distence!=0)
	{min_laser_distence=laser_distence;}
	HAL_TIM_Base_Start_IT(&htim9);
	#endif
	
}

// 定时器中断回调函数
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	
	 if(TIM9 == htim->Instance)
		{
			TaskRemarks();			
			if(reverse_flag>=1)
			{
				reverse_flag++;
				if(reverse_flag>100)
				{reverse_flag=0;}
			
			}
			
		__HAL_TIM_CLEAR_IT(&htim9, TIM_IT_UPDATE);
		}
		if(TIM11== htim->Instance)
		{
			
			msecond++;
			if(msecond>=1000)
			{
				second++;
				msecond=0;
				if(second>=60)
				{minute++;}
			}
			__HAL_TIM_CLEAR_IT(&htim11, TIM_IT_UPDATE);
		}
}
