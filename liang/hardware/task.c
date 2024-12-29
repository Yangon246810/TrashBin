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
//继电器触发
//B2----IN
//激光iic
//B13---SCL
//B10---SDA
//收到信号，第一个电机停止，一段时间之后再运行

uint16_t distance1 = 0;
uint16_t distance2 = 0;
uint16_t distance3 = 0;
uint16_t distance4 = 0;

uint16_t laser_distence=0;
uint16_t FirstMotorRunFlag=1;				//上电后电机先运行
uint16_t cnt1=0;
uint16_t state=0;
uint16_t working=0;
float distance_Real;
float distance[5];
int warnning=0;
char garbage='0';
Queue rabbish;

void task_run(void)
{

	
	if(usart1_buffer[0]!=0&&warnning!=1)//收到数据
	{
			motor_stop1();
			
		//HAL_UART_Transmit(&huart1, (uint8_t *)"motor_stop1\n",sizeof("motor_stop1\n"), HAL_MAX_DELAY);
		if(usart1_buffer[0]=='w')				//有警告
		{

			warnning=1;
			
			motor_setspeed2(900);
		}
		else if(usart1_buffer[0]!='w')															//没有警告，进入正常模式
		{
			cnt1=0;state=0;
			__HAL_TIM_CLEAR_IT(&htim4, TIM_IT_UPDATE);
			HAL_TIM_Base_Start_IT(&htim4);  //开始计时
			working=1;
			
		}
		usart1_buffer[0]=0;
	}
	
	if(warnning==1)								//进入警告模式
	{
		
		 motor_stop1();							//传送带1一直停止
		 warning();
		 if(isQueueEmpty(&rabbish)==true)	//队列为空，退出警告模式
		{warnning=0;}
	}
	else if(working==1)
	{
		
		normal();									//进入正常模式
		if(isQueueEmpty(&rabbish)==true)	//队列为空，退出正常模式
		{
			working=0;
			//HAL_UART_Transmit(&huart1, (uint8_t *)"break normal\n",sizeof("break normal\n"), HAL_MAX_DELAY);
		}
	}
		
}


void task_motor(void)
{
//	if(state==1)
//	{
//		motor_setspeed1(500);
//		motor_setspeed2(500);
//		motor_setspeed3(500);
//	}
	
}


//满载发m，解除满载发u
void task_sound(void)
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
    
	
}

void task_uart(void)
{

	Vofa_data(distance_Real,1, 2, 6,0, 0);
//	HAL_UART_Transmit(&huart1, (uint8_t *)"s",1, HAL_MAX_DELAY);
	
}

void task_oled(void)
{
	//检测到满载：tim9停止计时，所有工作停止，压缩机运动，运动完成后再继续工作

}

void task_vision(void)
{
	if(state==1)
		{
			motor_setspeed1(500);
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
	//HAL_UART_Transmit(&huart1, (uint8_t *)"in laser\n",sizeof("in laser\n"), HAL_MAX_DELAY);
	HAL_TIM_Base_Stop_IT(&htim9);	
//	laser_run();
	HAL_TIM_Base_Start_IT(&htim9);
	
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
