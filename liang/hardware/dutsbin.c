#include "main.h"
#include "motor.h"
#include "usart.h"
#include "dutsbin.h"
#include <stdbool.h>
#include "delay.h"
#include "tim.h"
#include "task.h"
//此文件存放垃圾处理的函数
//普通情况：收到分类数据之后，判断并回传，传送带1停止（一段时间之后重新启动），根据垃圾种类将垃圾桶转到指定位置，在垃圾到达激光模块并被检测到之后，发送‘f'给视觉
//warning情况：收到’w'进入，传送带1停止，传送带2超低速运行，垃圾桶先转动，运行到激光模块，发送‘f'，
//掉下去后激光模块可能显示大距离继续运行，直到再次被遮挡，然后把垃圾桶转到指定位置再运行，重复上述操作，直到存放的数组为空且激光测距为正常，退出该模式
//需要一个数组存放收到的数据
//

int warnning=0;
char garbage='0';
Queue rabbish;
// 初始化队列
void initQueue(Queue* q) {
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}

// 判断队列是否为空
bool isQueueEmpty(Queue* q) {
    return q->size == 0;
}

// 判断队列是否已满
bool isQueueFull(Queue* q) {
    return q->size == MAX_SIZE;
}

// 入队操作
bool enqueue(Queue* q, char garbage) {
    if (isQueueFull(q))
		{
        
        return false;
    }

    // 循环队列：尾索引需要取模以保持在数组范围内
    q->rear = (q->rear + 1) % MAX_SIZE;
    q->data[q->rear] = garbage;
    q->size++;

    
    return true;
}

// 出队操作
bool dequeue(Queue* q, char* garbage) {
    if (isQueueEmpty(q)) {
       
        return false;
    }

    // 取出队头元素
    *garbage = q->data[q->front];

    // 循环队列：头索引需要取模以保持在数组范围内
    q->front = (q->front + 1) % MAX_SIZE;
    q->size--;

    
    return true;
}

//usart1_buffer[0]不为空时调用这个函数
void normal()
{
	//HAL_UART_Transmit(&huart1,(uint8_t *)"in normal\n",sizeof("in normal\n"), HAL_MAX_DELAY);
	
	
	
	if(garbage=='0'||garbage=='w')								//处理完垃圾再处理下一个垃圾
	{dequeue(&rabbish, &garbage);}

	HAL_Delay(3000);
	/*
	
	  电机转到指定角度
	  激光模块检测到垃圾
	*/
	if(laser_distence<123)										//假设小于这个值
	{
		
		HAL_UART_Transmit(&huart1, (uint8_t *)"f", 1, HAL_MAX_DELAY);
		garbage='0';													//已经处理完这个垃圾
		HAL_TIM_Base_Stop_IT(&htim9);					//延时等这个垃圾掉下去
		HAL_Delay(500);
		HAL_TIM_Base_Start_IT(&htim9);
		
	}
}


void warning()
{
	//HAL_UART_Transmit(&huart1,(uint8_t *)"in warnning\n",sizeof("in warnning\n"), HAL_MAX_DELAY);
	switch(usart1_buffer[0])//回传
	{
		case '1':HAL_UART_Transmit(&huart1, (uint8_t *)"1", 1, HAL_MAX_DELAY);break;										//有害垃圾
		case '2':HAL_UART_Transmit(&huart1, (uint8_t *)"2", 1, HAL_MAX_DELAY);break;										//厨余垃圾
		case '3':HAL_UART_Transmit(&huart1, (uint8_t *)"3", 1, HAL_MAX_DELAY);break;										//其他垃圾
		case '4':HAL_UART_Transmit(&huart1, (uint8_t *)"4", 1, HAL_MAX_DELAY);break;										//可回收垃圾
		case 'e':HAL_UART_Transmit(&huart1, (uint8_t *)"e", 1, HAL_MAX_DELAY);usart1_buffer[0]=0;break;										//错误,存放的上一个垃圾编号应该出队并清零
		default:break;
	}
	
	if(usart1_buffer[0]!=0)																																							
	{enqueue(&rabbish, usart1_buffer[0]);usart1_buffer[0]=0;}					//队列有数据，入队并清空
	
	if(garbage=='0'||garbage=='w')																			//处理完垃圾再处理下一个垃圾
	{dequeue(&rabbish, &garbage);}
	else if(garbage=='1'||garbage=='2'||garbage=='3'||garbage=='4')
	{
		/*
	
	  电机转到指定角度
	  
	 */
		
		HAL_TIM_Base_Stop_IT(&htim9);									//延时等电机转过去
		HAL_Delay(100);
		HAL_TIM_Base_Stop_IT(&htim9);
		motor_setspeed2(900);													//电机转过去后再运行传送带2
	}
	/*
	
	  
	  激光模块检测到垃圾，传送带2运行一段时间，直到激光模块没有检测到就停止，然后转垃圾桶
		或者激光模块检测到垃圾，延时一段时间让垃圾掉下去，然后再转桶
	*/
	if(laser_distence<123)										//假设小于这个值
	{
		
		HAL_UART_Transmit(&huart1, (uint8_t *)"f", 1, HAL_MAX_DELAY);
		garbage='0';													//已经处理完这个垃圾
		HAL_TIM_Base_Stop_IT(&htim9);					//延时等这个垃圾掉下去
		HAL_Delay(500);
		HAL_TIM_Base_Start_IT(&htim9);
		motor_stop2();												//传送带停止
	}
}
