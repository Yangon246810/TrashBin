#include "main.h"
#include "tim.h"
#include "delay.h"
#include "oled.h"
#include "usart.h"
#include "control.h"
#include "low_fliter.h"
//A0-----TIM5_CH1,echo
//A1-----TIM5_CH2,echo
//A2-----TIM5_CH3,echo
//A3-----TIM5_CH4,echo
//A8-----trig1
//C7-----trig2
//C8-----trig3
//C9-----trig4
//

#define trig1_up               HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_SET)
#define trig1_down             HAL_GPIO_WritePin(GPIOA, GPIO_PIN_8, GPIO_PIN_RESET)
#define trig2_up               HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_SET)
#define trig2_down             HAL_GPIO_WritePin(GPIOC, GPIO_PIN_7, GPIO_PIN_RESET)
#define trig3_up               HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_SET)
#define trig3_down             HAL_GPIO_WritePin(GPIOC, GPIO_PIN_8, GPIO_PIN_RESET)
#define trig4_up               HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_SET)
#define trig4_down             HAL_GPIO_WritePin(GPIOC, GPIO_PIN_9, GPIO_PIN_RESET)

#define echo1_get              HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_0)
#define echo2_get              HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_1)
#define echo3_get              HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_2)
#define echo4_get              HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_3)

float distance1 = 0;																									// 这四个是超声波模块获得的距离，实际上只有第一个有被用到
float distance2 = 0;	
float distance3 = 0;	
float distance4 = 0;	

float distance_Real;																									// 一系列滤波后得到的超声波距离
float distance[5]={100,100,100,100,100};																										// 超声波距离平滑滤波数组

uint32_t capture_Buf[3] = {0};   																			// 存放计数值
uint8_t capture_Cnt = 0;    																					// 状态标志位
uint32_t high_time;   																								// 高电平时间

uint16_t msHcCount = 0;
uint16_t channel =1;																									// 通道

filter_t sound_filter = {0};																					// 超声波滤波结构体


uint16_t Hcsr04GetLength_1(void )
{
		if(channel!=1)
			{return 10000;}
				trig1_down;
         HAL_Delay(50);
        trig1_up;
         HAL_Delay(20); // 延时 20us
        trig1_down;
        
		switch (capture_Cnt)
			{
				case 0:
					capture_Cnt++;
					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5, TIM_CHANNEL_1, TIM_INPUTCHANNELPOLARITY_RISING);
					HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_1);	//启动输入捕获  
					channel=1;
					break;
				case 3:
					if(capture_Buf[1]>capture_Buf[0])
					{high_time = capture_Buf[1]- capture_Buf[0];}    //高电平时间
					capture_Cnt = 0;  //清空标志位
					channel=1;
					break;
			}
    return high_time ; 
}


//uint16_t Hcsr04GetLength_2(void )
//{
//			if(channel!=2)
//			{return 10000;}
//				trig2_down;
//         HAL_Delay(50);
//        trig2_up;
//         HAL_Delay(10); // 延时 20us
//        trig2_down;
//        
//		switch (capture_Cnt)
//			{
//				case 0:
//					capture_Cnt++;
//					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5, TIM_CHANNEL_2, TIM_INPUTCHANNELPOLARITY_RISING);
//					HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_2);	//启动输入捕获    
//					channel=2;				
//					break;
//				case 3:
//					if(capture_Buf[1]>capture_Buf[0])
//					{high_time = capture_Buf[1]- capture_Buf[0];}    //高电平时间
//					capture_Cnt = 0;  //清空标志位
//					channel=3;
//					break;
//			}
//    return high_time ; 
//	
//}
//uint16_t Hcsr04GetLength_3(void )
//{
//				if(channel!=3)
//				{return 10000;}
//				trig3_down;
//         HAL_Delay(50);
//        trig3_up;
//         HAL_Delay(10); // 延时 20us
//        trig3_down;
//        
//		switch (capture_Cnt)
//			{
//				case 0:
//					capture_Cnt++;
//					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5, TIM_CHANNEL_3, TIM_INPUTCHANNELPOLARITY_RISING);
//					HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_3);	//启动输入捕获  
//					channel=3;
//					break;
//				case 3:
//					if(capture_Buf[1]>capture_Buf[0])
//					{high_time = capture_Buf[1]- capture_Buf[0];}    //高电平时间
//					capture_Cnt = 0;  //清空标志位
//					channel=4;
//					break;
//			}
//    return high_time ; 
//	
//}

//uint16_t Hcsr04GetLength_4(void )
//{
//				if(channel!=4)
//				{return 10000;}
//				trig4_down;
//         HAL_Delay(50);
//        trig4_up;
//         HAL_Delay(10); // 延时 20us
//        trig4_down;
//        
//		switch (capture_Cnt)
//			{
//				case 0:
//					capture_Cnt++;
//					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5, TIM_CHANNEL_4, TIM_INPUTCHANNELPOLARITY_RISING);
//					HAL_TIM_IC_Start_IT(&htim5, TIM_CHANNEL_4);	//启动输入捕获      
//					channel=4;
//					break;
//				case 3:
//					if(capture_Buf[1]>capture_Buf[0])
//					{high_time = capture_Buf[1]- capture_Buf[0];}    //高电平时间
//					capture_Cnt = 0;  //清空标志位
//					channel=1;
//					break;
//			}
//    return high_time ; 
//	
//}
void sound_distense_get(void)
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


void HAL_TIM_IC_CaptureCallback(TIM_HandleTypeDef *htim)
{
	
    if(TIM5 == htim->Instance)
	 {
			switch(capture_Cnt)
			{
				case 1:
//					capture_Buf[0] = HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_1);//获取当前的捕获值.
						capture_Buf[0] =0;
						__HAL_TIM_SET_COUNTER(&htim5, 0); 
				switch(channel)
				{
					case 1:
					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5,TIM_CHANNEL_1,TIM_ICPOLARITY_FALLING);break;  //设置为下降沿捕获
//					case 2:
//					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5,TIM_CHANNEL_2,TIM_ICPOLARITY_FALLING);break;
//					case 3:
//					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5,TIM_CHANNEL_3,TIM_ICPOLARITY_FALLING);break;
//					case 4:
//					__HAL_TIM_SET_CAPTUREPOLARITY(&htim5,TIM_CHANNEL_4,TIM_ICPOLARITY_FALLING);break;
				}
					capture_Cnt++;
					break;
				case 2:
					switch(channel)
				{
					case 1:
					capture_Buf[1] = HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_1);//获取当前的捕获值.
					HAL_TIM_IC_Stop_IT(&htim5,TIM_CHANNEL_1); //停止捕获 
					break;
//					case 2:
//					capture_Buf[1] = HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_2);//获取当前的捕获值.
//					HAL_TIM_IC_Stop_IT(&htim5,TIM_CHANNEL_2); //停止捕获 
//					break;
//					case 3:
//					capture_Buf[1] = HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_3);//获取当前的捕获值.
//					HAL_TIM_IC_Stop_IT(&htim5,TIM_CHANNEL_3); //停止捕获 
//					break;
//					case 4:
//					capture_Buf[1] = HAL_TIM_ReadCapturedValue(&htim5,TIM_CHANNEL_4);//获取当前的捕获值.
//					HAL_TIM_IC_Stop_IT(&htim5,TIM_CHANNEL_4); //停止捕获 
//					break;
				}
				__HAL_TIM_SET_COUNTER(&htim5, 0); // 清空定时器计数值
					capture_Cnt++;    
			}
			
	
	}
	 

}

