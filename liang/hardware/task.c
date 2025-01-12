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
//引脚选择
//超声波：
//A0-----TIM5_CH1,echo
//A8-----trig1

//舵机（电机）：
//B7-----TIM4_CH1
//B6-----TIM4_CH2

//电机：
//A5-----TIM2_CH1，motor1
//A6-----TIM3_CH1，motor2
//A7-----TIM3_CH2，motor3

//串口：
//A9-----USART1_TX，视觉用
//A10----USART1_RX，视觉用
//A12----USART6_RX，电机用
//C6-----USART6_TX，电机用
//A2-----USART2_TX,调试供蓝牙模块用
//A3-----USART2_RX,调试供蓝牙模块用

//oled
//B8-----SDA
//B9-----SCL

//关机信号----A4

//压缩杆
//B2----AIN1
//B1---AIN2

//激光iic
//B13---SCL(蓝色)
//B10---SDA(绿色)
//收到信号，第一个电机停止，一段时间之后再运行
#define   putter_period					10	//单位为秒

float distance1 = 0;
float distance2 = 0;
float distance3 = 0;
float distance4 = 0;

uint16_t laser_distence=0;					//激光传感器检测的距离
uint16_t min_laser_distence=200;
uint16_t FirstMotorRunFlag=1;				//上电后电机先运行
uint16_t cnt1=0;										//电机停止计数的
uint16_t state=0;										//电机停止标志位
uint16_t working=0;									//是否进入工作状态
float distance_Real;								//一系列滤波后得到的超声波距离
float distance[5];
int full=0;
int putter_count=0;									//用来计算推杆的运行时间的

void task_run(void)																										//串口1收到信号只是将信号入队，对接受数组清空则在这个任务中完成
{
	if(full==1)
	{return;}
	if(usart1_buffer[0]!=0&&warnning!=1)																//收到数据
	{
				motor_stop1();																								//电机1先停止				
			//HAL_UART_Transmit(&huart1, (uint8_t *)"motor_stop1\n",sizeof("motor_stop1\n"), HAL_MAX_DELAY);
			if(usart1_buffer[0]=='w')																				//有警告
			{

				warnning=1;																										//进入警告模式，电机1一直停止
				
				motor_setspeed2(900,59999);																					//电机2速度变慢
			}
			else if(usart1_buffer[0]!='w')																	//没有警告，进入正常模式
			{
				cnt1=0;state=0;																								//下面几行：电机1停止一段时间后启动
				__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
				HAL_TIM_Base_Start_IT(&htim4);  //开始计时
				working=1;																										//没有警告就进入工作状态
				
			}
			usart1_buffer[0]=0;
	}
		
}


void task_normal(void)
{
	if(full==1)
	{return;}
	if(working!=1)
	{return;}
	else if(working==1)																									//工作，进入正常模式
	{
		
			normal();																												//进入正常模式
			if(garbage=='0')																								//(队列为空，才退出正常模式)应该是队列为空，并且发f后才退出，否则不会发f，并且开始超声波探测
			{
				working=0;
				sound_detect=1;
				//HAL_UART_Transmit(&huart1, (uint8_t *)"break normal\n",sizeof("break normal\n"), HAL_MAX_DELAY);
			}
	}
	
	
}



void task_waining(void)
{
	if(full==1)
	{return;}
	if(warnning!=1)
	{return;}
	else if(warnning==1)																									//进入警告模式
	{
			 motor_setspeed2(900,59999);																					//电机2速度变慢
			 motor_stop1();																										//传送带1一直停止
			 warning();																												//警告模式运行函数
			 if(garbage=='0'&&isQueueEmpty(&rubbish)==true)																									//队列为空，才退出警告模式，并且开始超声波探测
			{
				warnning=0;
				sound_detect=1;
				motor_setspeed1(500,19999);																						//电机1恢复正常
				motor_setspeed2(500,19999);																						//电机2恢复正常
			}
	}
	
}


int a=0;
void task_motor(void)
{
	if(full==1)
	{return;}
//	if(state==1)
//	{
//		motor_setspeed1(500);
//		motor_setspeed2(500);
//		motor_setspeed3(500);
//	}
//	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,1);
//	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,0);
	
//	motor_setangle(270);
//	 motor_buttom_test();
//	
//	HAL_TIM_Base_Stop_IT(&htim9);																				//延时等电机转过去
//	HAL_UART_Transmit(&huart2, (uint8_t *)"indelay\n",sizeof("indelay\n"), HAL_MAX_DELAY);
//	int i=21474847;
//	i=i*3;
//	while(i)
//	{i--;}
////	HAL_Delay(5000);
//	HAL_UART_Transmit(&huart2, (uint8_t *)"outdelay\n",sizeof("outdelay\n"), HAL_MAX_DELAY);
//	HAL_TIM_Base_Start_IT(&htim9);
	
}


//满载发m，解除满载发u
//这一大段就是给超声波距离加各种滤波
void task_sound(void)
{
	if(full==1)
	{return;}
	if(sound_detect==1)
	{		
			distance1 = Hcsr04GetLength_1();
			distance1 = Low_Filter_Out(&sound_filter, distance1);
			distance1 =KalmanFilter(&kfp, distance1);
			for(int i=0;i<4;i++)
				{
						distance[i] = distance[i+1];
						
				}
				distance[4] = (float)distance1;
				

			 distance_Real = (0.1*distance[0] + 0.1*distance[1] + 0.1*distance[2] + 0.25*distance[3] + 0.45*distance[4]);
					
				#if(USE_SOUND)
				if(distance_Real<MAX_SOUND_DISTANCE)														//进入满载模式,其它所有任务停止
				{full=1;putter_count=0;}
				#endif
	}
}

void task_uart(void)
{
	if(full==1)
	{return;}
		Vofa_data(distance_Real,laser_distence, min_laser_distence, 6,0, 0);
//	HAL_UART_Transmit(&huart1, (uint8_t *)"s",1, HAL_MAX_DELAY);
	
}

void task_oled(void)
{
	
	//检测到满载：tim9停止计时，所有工作停止，压缩机运动，运动完成后再继续工作
	
	
	//这里要加上把当前垃圾桶移到推杆下方的代码
	
	//
	if(full==1)
	{
		putter_count++;
		motor_stop1();
		motor_stop2();
		if(putter_count<putter_period*1000/task_oled_period)									//一个伸周期，推杆伸
		{	
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_SET);															//这两句是推杆伸出
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET);
		}
		else if(putter_count>putter_period*1000/task_oled_period&&putter_count<2*putter_period*1000/task_oled_period)			//一个缩周期，推杆缩
		{
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_RESET);															//这两句是推杆收缩
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_SET);
		}
		else if(putter_count>2*putter_period*1000/task_oled_period)
		{
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_RESET);															//这两句是推杆不动
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,GPIO_PIN_RESET);
			full=0;
			
		}
	}

}

//这里重新启动电机1，并且接收关机信号
void task_vision(void)
{
	if(full==1)
	{return;}
	if(state==1)
		{
			motor_setspeed1(500,19999);
			//HAL_UART_Transmit(&huart1, (uint8_t *)"motor_setspeed1\n",sizeof("motor_setspeed1\n"), HAL_MAX_DELAY);
			HAL_TIM_Base_Stop_IT(&htim4);  // 停止定时器并禁用定时器中断
			state=0;
		}
		
	if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4)==SET)//关机信号
	{
		
		//HAL_UART_Transmit(&huart1, (uint8_t *)"motor_setspeed1\n",sizeof("motor_setspeed1\n"), HAL_MAX_DELAY);
	}
		
}

void task_laser(void)
{
	if(full==1)
	{return;}
	//HAL_UART_Transmit(&huart1, (uint8_t *)"in laser\n",sizeof("in laser\n"), HAL_MAX_DELAY);
	#if(USE_LASER)
	HAL_TIM_Base_Stop_IT(&htim9);	
	laser_run();
	if(laser_distence<min_laser_distence)
	{min_laser_distence=laser_distence;}
	HAL_TIM_Base_Start_IT(&htim9);
	#endif
}


void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
	
	 if(TIM9 == htim->Instance)
		{
			TaskRemarks();			
		
		__HAL_TIM_CLEAR_IT(&htim9, TIM_IT_UPDATE);
		}
		if(TIM4 == htim->Instance)
		{
			
			cnt1++;
			if(cnt1>250)											//9秒后电机运行
			{state=1;cnt1=0;}
			__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
		}
}
