#include "main.h"
#include "motor.h"
#include "usart.h"
#include "dutsbin.h"
#include <stdbool.h>
#include "delay.h"
#include "tim.h"
#include "task.h"
#include "laser.h"
#include "sound.h"
#include "period.h"
#include <stdlib.h>
#include "fulldetect.h"
#include "control.h"
#include "servo.h"
// 此文件存放垃圾处理的函数
// 普通情况：收到分类数据之后，判断并回传，传送带1停止（一段时间之后重新启动），根据垃圾种类将垃圾桶转到指定位置，在垃圾到达激光模块并被检测到之后，延时一段时间，保证垃圾掉下去，
// 再发送‘f'给视觉

// warning情况：收到’w'进入，传送带1停止，传送带2超低速运行，垃圾桶先转动，运行到激光模块，激光模块就会检测到有垃圾，然后等待垃圾掉下去
// 掉下去后，激光模块检测到没有垃圾，发送‘f’，然后停止一段时间，再出队一个垃圾，先让垃圾桶转过去，再开始运行第二层
// 直到再次被遮挡，重复上述操作，直到存放的数组为空且激光测距为正常，退出该模式
// 
#define 	SAMPLE_COUNT 					25 																		// 激光模块连续采样次数	
uint8_t below_threshold_count = 0;  																	// 超声波模块记录连续小于阈值的次数
uint16_t idle_count=0;																								// 空闲任务计数，用于计算超声波检测运行的时间
char garbage='0';									// 代表当前垃圾的字符
uint8_t rubbishnum=0;
rubbish_num *head = NULL;  // 链表头
rubbish_num *now_rubbish;
// 入队操作，将新垃圾添加到链表尾部
void enqueue(rubbish_num **head, int number,uint8_t type)
{
		uint8_t a=number+0x30;
    rubbish_num *new_rubbish = (rubbish_num *)malloc(sizeof(rubbish_num));
    if (new_rubbish == NULL) {
        // 内存分配失败的处理
        return;
    }

    new_rubbish->number = number;
    new_rubbish->finish = 0;  // 新垃圾默认未处理完成
    new_rubbish->next = NULL;
		new_rubbish->type = type;
		new_rubbish->detect=0;
    if (*head == NULL)
		{
        *head = new_rubbish;  // 链表为空时，新垃圾成为头节点
			HAL_UART_Transmit(&huart2, (uint8_t *)"head node",sizeof("head node"), HAL_MAX_DELAY);
			HAL_UART_Transmit(&huart2, &a,1, HAL_MAX_DELAY);
    } 
		else 
		{
        rubbish_num *temp = *head;
        while (temp->next != NULL) 
				{
            temp = temp->next;
        }
        temp->next = new_rubbish;  // 将新垃圾添加到链表尾部
				HAL_UART_Transmit(&huart2, (uint8_t *)"rubbish add success,number:",sizeof("rubbish add success,number:"), HAL_MAX_DELAY);
				
				HAL_UART_Transmit(&huart2, &a,1, HAL_MAX_DELAY);
    }
}

// 出队操作，处理完成的垃圾
void dequeue(rubbish_num **head, int number) {
    rubbish_num *temp = *head;
    rubbish_num *prev = NULL;
		uint8_t a=number+0x30;
    // 查找指定编号的垃圾
    while (temp != NULL && temp->number != number) {
        prev = temp;
        temp = temp->next;
    }
		motor_setspeed2(900,25999,1);	
    if (temp == NULL)
		{
//			HAL_UART_Transmit(&huart2, (uint8_t *)"this delete rubbish not found",sizeof("this delete rubbish not found"), HAL_MAX_DELAY);
        return;  // 找不到指定编号的垃圾
    }

    // 标记垃圾为已处理
    temp->finish = 1;

    // 如果是头节点
    if (prev == NULL)
		{
        *head = temp->next;
			HAL_UART_Transmit(&huart2, (uint8_t *)"head delete success,number:",sizeof("head delete success,number:"), HAL_MAX_DELAY);
			HAL_UART_Transmit(&huart2, &a,1, HAL_MAX_DELAY);
    } 
		else
		{
        prev->next = temp->next;
			HAL_UART_Transmit(&huart2, (uint8_t *)"rubbish delete success,number:",sizeof("rubbish delete success,number:"), HAL_MAX_DELAY);			
			HAL_UART_Transmit(&huart2, &a,1, HAL_MAX_DELAY);
    }

    free(temp);  // 释放处理完成的垃圾
}

// 清空整个垃圾队列
void clear_rubbish_queue(rubbish_num **head) {
    rubbish_num *current = *head;
    rubbish_num *next = NULL;
    
    // 遍历整个链表
    while (current != NULL) {
        next = current->next;  // 保存下一个节点的指针
        free(current);         // 释放当前节点
        current = next;        // 移动到下一个节点
    }
    
    *head = NULL;  // 将头指针设置为NULL
    
   
}

int get_num(uint8_t c)
{
	switch(c)
	{
		case '0':return 0;
		case '1':return 1;
		case '2':return 2;
		case '3':return 3;
		case '4':return 4;
		case '5':return 5;
		case '6':return 6;
		case '7':return 7;
		case '8':return 8;
		case '9':return 9;
		default:return 100;
	}
	
}

// 开始函数
void Start(int mode)
{
	switch(mode)
	{
		case 1:motor_setspeed2(500,20999,1);break;
		case 2:motor_setspeed2(500,39999,1);break;
		default:break;
	}
}
// 传送带停止函数
void Stop(int mode)
{
//	motor_stop1();
//	motor_stop2();
//	HAL_TIM_Base_Stop_IT(&htim9);																						// 延时等这个垃圾掉下去,大概2s
//	int i=21474847;
//	i=i*3;
//	while(i)
//	{i--;}
//	
//	HAL_TIM_Base_Start_IT(&htim9);		
	Start(mode);
}



void StandBy(void)
{

//	HAL_UART_Transmit(&huart2, (uint8_t *)"standby",sizeof("standby"), HAL_MAX_DELAY);
		motor_setspeed1(500,19999,0);
		motor_setspeed2(500,39999,0);
//		motor_stop2();
			
	
//		if(idle_count<1*1000/task_run_period)															// 在10s周期内，持续检测激光距离
//		{			
//			idle_count++;	
//			
////			 HAL_UART_Transmit(&huart2, (uint8_t *)"s",sizeof("s"), HAL_MAX_DELAY);
//			if(laser_distence<MAX_LASER_DISTENCE)														// 进入满载模式,其它所有任务停止
//			{
//					below_threshold_count++;
//					if (below_threshold_count >= SAMPLE_COUNT)									//检测距离小于正常值的次数超过一定值
//					{full=1;putter_count=0;below_threshold_count = 0;return;} 				  // 重置计数器
//						
//			}
//			else 
//			{below_threshold_count = 0;}  																	// 如果采样值大于阈值，重置计数器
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

int first=0;
int a=0;
void Full_Detect(void)
{
	motor_setspeed1(500,19999,0);
	motor_setspeed2(500,39999,0);
	if(a<65)
	{a++;}
	else
	{
		HAL_UART_Transmit(&huart2, (uint8_t *)"detect1",sizeof("detect1"), HAL_MAX_DELAY);
		if(detstate==2)//表示下一步应该是转过边缘
		{
			det=1;															//关闭检测
			buttom_motor_set_angle(2);					//转过边缘
			now-=90;														//当前桶位变化
			if(now<0)
			now=270;
			detstate=1;													//标志位转换
		}
		else if(detstate==1)									//表示下一步准备检测
		{
			det=0;															//开启检测
			buttom_motor_set_angle(1);					//转过桶
			below_threshold_count=0;						//阈值清零
			detstate=2;													//标志位转换
		}
		a=0;
	}
	
	if(det==0)																					//正在检测满载
	{
//				 HAL_UART_Transmit(&huart2, (uint8_t *)"detect",sizeof("detect"), HAL_MAX_DELAY);
//		Vofa_data(laser_distence, below_threshold_count,0,0,0,MAX_LASER_DISTENCE);
		if(laser_distence<MAX_LASER_DISTENCE)																		// 进入满载模式,其它所有任务停止
		{
				below_threshold_count++;
				if (below_threshold_count >= SAMPLE_COUNT)													//检测距离小于正常值的次数超过一定值
				{full=1;putter_count=0;below_threshold_count = 0;return;} 				  // 重置计数器
//					
		}
		else 
		{below_threshold_count = 0;}  				
		
	}
	else
	{
//	Vofa_data(300,0,0,0,0,MAX_LASER_DISTENCE);
	}
}

void normal(void)
{
	if(reverse_flag>=1)
	{motor_setspeed1(500,19999,1);}
	else if(reverse_flag==0)
	{motor_stop1();}
	if(det==0)											//正在检测满载
	{
		motor_stop2();
		det=1;
		
		HAL_TIM_Base_Stop_IT(&htim9);				//等转过桶																	
		int i=21474847;
		i=i*2;
		while(i)
		{i--;}
		HAL_TIM_Base_Start_IT(&htim9);	
		
		buttom_motor_set_angle(2);					//转回边缘准备分类
		now-=90;														//当前桶位变化
		if(now<0)
		now=270;
		detstate=1;													//标志位转换
	}
//	HAL_UART_Transmit(&huart2, (uint8_t *)"normal",sizeof("normal"), HAL_MAX_DELAY);
//	HAL_UART_Transmit(&huart2, &garbage,1, HAL_MAX_DELAY);
		HAL_TIM_Base_Stop_IT(&htim9);			
		int i=21474847;
		i=i;
		while(i)
		{i--;}
		HAL_TIM_Base_Start_IT(&htim9);	
		
	motor_setspeed2(900,15999,1);	
	if(head->detect==0)																				// 没有分类的垃圾
	{
		
		switch (head->type)
		{
			case'1':motor_setangle_relatively(now,Hazardous);Stop(now_mode);motor_setspeed2(900,12999,1);now=Hazardous;open_the_door();break;																		// 有害垃圾
			case'2':motor_setangle_relatively(now,Food);Stop(now_mode);motor_setspeed2(900,12999,1);now=Food;open_the_door();break;																							// 厨余垃圾
			case'3':motor_setangle_relatively(now,Other);Stop(now_mode);motor_setspeed2(900,12999,1);now=Other;open_the_door();break;																						// 其他垃圾
			case'4':motor_setangle_relatively(now,Recyclable);Stop(now_mode);motor_setspeed2(900,12999,1);now=Recyclable;open_the_door();break;																	// 可回收垃圾
			default:break;
			
		}
		head->detect=1;
	}
	
}

// 注：每隔一段时间会执行这个函数，间隔时间在period.h中
void warning(void)
{
	if(reverse_flag>=1)
	{motor_setspeed1(500,19999,1);}
	else if(reverse_flag==0)
	{motor_stop1();}
	
	if(det==0)											//正在检测满载
	{
		motor_stop2();
		det=1;
		HAL_TIM_Base_Stop_IT(&htim9);																					
		int i=21474847;
		i=i*2;
		while(i)
		{i--;}
		HAL_TIM_Base_Start_IT(&htim9);	
		buttom_motor_set_angle(2);					//转回边缘准备分类
		now-=90;														//当前桶位变化
		if(now<0)
		now=270;
		detstate=1;													//标志位转换
	}
		HAL_TIM_Base_Stop_IT(&htim9);			
		int i=21474847;
		i=i;
		while(i)
		{i--;}
		HAL_TIM_Base_Start_IT(&htim9);	
	motor_setspeed2(900,25999,1);	
		
	if(head->detect==0)
	{
		
		switch (head->type)
		{
			case'1':motor_setangle_relatively(now,Hazardous);Stop(now_mode);now=Hazardous;open_the_door();break;																				// 有害垃圾
			case'2':motor_setangle_relatively(now,Food);Stop(now_mode);now=Food;open_the_door();break;																							// 厨余垃圾
			case'3':motor_setangle_relatively(now,Other);Stop(now_mode);now=Other;open_the_door();break;																						// 其他垃圾
			case'4':motor_setangle_relatively(now,Recyclable);Stop(now_mode);now=Recyclable;open_the_door();break;																				// 可回收垃圾
			default:break;
		}
		head->detect=1;
	}
	
}
