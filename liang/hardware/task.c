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
#define 	SAMPLE_COUNT 					20 																		// 超声波模块连续采样次数	

int now=0;																														// 记录当前垃圾桶的位置	
uint16_t idle_count=0;																								// 空闲任务计数，用于计算超声波检测运行的时间
uint16_t laser_distence=0;																						// 激光传感器检测的距离
uint16_t min_laser_distence=200;																			// 激光传感器检测到的最小距离，调试用	
uint16_t min_sound_distence;
uint16_t last_laser_distance;
uint16_t cnt1=0;																											// 电机停止计数的
uint16_t state=0;																											// 电机停止标志位
uint16_t working=0;																										// 是否进入工作状态
uint8_t below_threshold_count = 0;  																	// 超声波模块记录连续小于阈值的次数
int full=0;																														// 满载标志位
int putter_count=0;																										// 用来计算推杆的运行时间的
int queue_num;
// 空闲状态下正常跑的任务
void task_run(void)																										// 串口1收到信号只是将信号入队，对接受数组清空则在这个任务中完成
{
	if(full==1)
	{return;}
	if(usart1_buffer[0]!=0&&warnning!=1)																// 收到数据
	{
				motor_stop1();																								// 电机1先停止				
			// HAL_UART_Transmit(&huart1, (uint8_t *)"motor_stop1\n",sizeof("motor_stop1\n"), HAL_MAX_DELAY);
			if(usart1_buffer[0]=='w')																				// 如果有警告
			{
				warnning=1;																										// 进入警告模式，电机1一直停止			
				motor_setspeed2(900,59999);																					// 电机2速度变慢
			}
			else if(usart1_buffer[0]!='w'&&usart1_buffer[0]!='q')																	// 没有警告，进入正常模式
			{
				cnt1=0;state=0;																								// 下面几行：电机1停止一段时间后启动
				__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
				HAL_TIM_Base_Start_IT(&htim4);  // 开始计时
				working=1;																										// 没有警告就进入工作状态
				
			}
			else if(usart1_buffer[0]=='q')																	// 没有警告，进入正常模式
			{
				cnt1=0;state=0;																								// 下面几行：电机1停止一段时间后启动
				__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
				HAL_TIM_Base_Start_IT(&htim4);  // 开始计时
																														// 没有警告就进入工作状态
				
			}
			
			usart1_buffer[0]=0;																							// 清空串口收到的垃圾信息
	}
	/*
	空闲状态，底部垃圾桶转动，超声波模块依次检测有没有满载
	对应第二个环节：可不经过分类装置直接投入垃圾桶，并且可以选用任何一个垃圾桶
	
	*/
	if(working==0&&warnning==0)																					// 空闲模式，周期为10s
	{
		 
//		if(idle_count<1*1000/task_run_period)														// 在周期内，持续检测超声波距离
//		{
//			
//			idle_count++;
//			sound_distense_get();
//			
//		}
//		else
//		{
//			idle_count=0;																										// 计数置0
//			now+=90;																												// 下一个桶
//			below_threshold_count = 0;
//			if(now>300)
//			{now=0;}
//			motor_setangle(now);
//			HAL_TIM_Base_Stop_IT(&htim9);																		// 延时等电机转过去，大概4s
//			int i=21474847;				
//			i=i*4;				
//			while(i)				
//			{i--;}				
//			HAL_TIM_Base_Start_IT(&htim9);																	// 延时结束
//			
//		}
	}
	
		
}

// 检测到单个垃圾会进入正常处理模式
void task_normal(void)
{
	if(full==1)
	{return;}
	if(working!=1)
	{return;}
	else if(warnning==1)
	{return;}
	else if(working==1)																									// 工作，进入正常模式
	{
		
			normal();																												// 进入正常模式
			if(garbage=='0'&&isQueueEmpty(&rubbish)==true)																								// (队列为空，才退出正常模式)应该是队列为空，并且发f后才退出，否则不会发f，并且开始超声波探测
			{
				working=0;
				idle_count=0;
				// HAL_UART_Transmit(&huart1, (uint8_t *)"break normal\n",sizeof("break normal\n"), HAL_MAX_DELAY);
			}
	}
	
	
}


// 检测到多个垃圾，进入警告模式
void task_waining(void)
{
	if(full==1)
	{return;}
	if(warnning!=1)
	{return;}
	else if(warnning==1)																												// 进入警告模式
	{
			 motor_setspeed2(900,59999);																						// 电机2速度变慢
			 motor_stop1();																													// 传送带1一直停止
			 warning();																															// 警告模式运行函数，并且开始超声波探测
			if(garbage=='0'&&isQueueEmpty(&rubbish)==true)																												// (队列为空，才退出正常模式)应该是队列为空，并且发f后才退出，否则不会发f，并且开始超声波探测
			{
				warnning=0;	
				idle_count=0;
				motor_setspeed1(500,19999);																						// 电机1恢复正常
				motor_setspeed2(500,19999);																						// 电机2恢复正常
			}
	}
	
}


int a=0;
// 这个任务供调试使用
void task_motor(void)
{
	if(full==1)
	{return;}
// 	if(state==1)
// 	{
// 		motor_setspeed1(500);
// 		motor_setspeed2(500);
// 		motor_setspeed3(500);
// 	}
// 	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,1);
// 	HAL_GPIO_WritePin(GPIOB,GPIO_PIN_1,0);
	
// 	motor_setangle(270);
// 	 motor_buttom_test();
// 	
// 	HAL_TIM_Base_Stop_IT(&htim9);																				// 延时等电机转过去
// 	HAL_UART_Transmit(&huart1, (uint8_t *)"indelay",sizeof("indelay"), HAL_MAX_DELAY);
// 	int i=21474847;一个大概1s
// 	i=i*1;
// 	while(i)
// 	{i--;}
// // 	HAL_Delay(5000);
// 	HAL_UART_Transmit(&huart1, (uint8_t *)"outdelay",sizeof("outdelay"), HAL_MAX_DELAY);
// 	HAL_TIM_Base_Start_IT(&htim9);
	
}


// 满载发m，解除满载发u
// 这一大段就是给超声波距离加各种滤波
void task_sound(void)
{
	if(full==1)
	{return;}
//	sound_distense_get();	
	if(distance_Real<min_sound_distence)
	{min_sound_distence=distance_Real;}
	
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
	if(full==1)
	{return;}
	queue_num=getQueueSize(&rubbish);
//	Vofa_data(distance_Real,min_sound_distence,laser_distence, min_laser_distence,queue_num,0);
// 	HAL_UART_Transmit(&huart1, (uint8_t *)"s",1, HAL_MAX_DELAY);HAL_UART_Transmit(&huart1, (uint8_t *)"s",1, HAL_MAX_DELAY);
	
}

// 这个任务实现电动推杆的功能
void task_oled(void)
{
	// 检测到满载：tim9停止计时，所有工作停止，压缩机运动，运动完成后再继续工作	
	// 这里要加上把当前垃圾桶移到推杆下方的代码
	// 
	if(full==1)
	{
		putter_count++;
		motor_stop1();																																	// 两个电机都停止工作
		motor_stop2();
		if(putter_count==1)
		{HAL_UART_Transmit(&huart1, (uint8_t *)"m",1, HAL_MAX_DELAY);}									// 满载发m
		if(putter_count<putter_period*1000/task_oled_period)														// 一个伸周期，推杆伸
		{	
			if(putter_count==1)
			{HAL_UART_Transmit(&huart2, (uint8_t *)"shen kai shi \n",sizeof("shen kai shi \n"), HAL_MAX_DELAY);}
			HAL_GPIO_WritePin(GPIOB,GPIO_PIN_2,GPIO_PIN_SET);															// 这两句是推杆伸出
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
			motor_setspeed1(500,19999);
			motor_setspeed2(500,19999);
			HAL_UART_Transmit(&huart1, (uint8_t *)"u",1, HAL_MAX_DELAY);										// 解除满载发u
		}
	}

}

// 这里重新启动电机1，并且接收关机信号
void task_vision(void)
{
	if(full==1)
	{return;}
	if(state==1)
		{
			motor_setspeed1(500,19999);
			// HAL_UART_Transmit(&huart1, (uint8_t *)"motor_setspeed1\n",sizeof("motor_setspeed1\n"), HAL_MAX_DELAY);
			HAL_TIM_Base_Stop_IT(&htim4);  //  停止定时器并禁用定时器中断
			state=0;
		}
		
	if(HAL_GPIO_ReadPin(GPIOA,GPIO_PIN_4)==SET)// 关机信号
	{
		
//		 HAL_UART_Transmit(&huart2, (uint8_t *)"s",sizeof("s"), HAL_MAX_DELAY);
		motor_setangle(0);
	}
		
}

// 这个任务是激光模块检测距离的
void task_laser(void)
{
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
		
		__HAL_TIM_CLEAR_IT(&htim9, TIM_IT_UPDATE);
		}
		if(TIM4 == htim->Instance)
		{
			
			cnt1++;
			if(cnt1>250)											// 9秒后电机运行
			{state=1;cnt1=0;}
			__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
		}
}
