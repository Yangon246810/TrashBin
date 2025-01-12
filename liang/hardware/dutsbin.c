#include "main.h"
#include "motor.h"
#include "usart.h"
#include "dutsbin.h"
#include <stdbool.h>
#include "delay.h"
#include "tim.h"
#include "task.h"
#include "laser.h"
//此文件存放垃圾处理的函数
//普通情况：收到分类数据之后，判断并回传，传送带1停止（一段时间之后重新启动），根据垃圾种类将垃圾桶转到指定位置，在垃圾到达激光模块并被检测到之后，发送‘f'给视觉
//warning情况：收到’w'进入，传送带1停止，传送带2超低速运行，垃圾桶先转动，运行到激光模块，发送‘f'，
//掉下去后激光模块可能显示大距离继续运行，直到再次被遮挡，然后把垃圾桶转到指定位置再运行，重复上述操作，直到存放的数组为空且激光测距为正常，退出该模式
//需要一个数组存放收到的数据
//


int warnning=0;
char garbage='0';
int sound_detect=0;								//是否启动超声波探测
int edge=0;												//这个是激光模块检测到垃圾，到垃圾完全掉下垃圾桶需要的标志位
Queue rubbish;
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
void normal(void)
{
	
	if(garbage=='0'||garbage=='w')																						//garbage为’0‘或’w‘，表示准备处理下一个垃圾，则出队一个垃圾
	{dequeue(&rubbish, &garbage);}																						//垃圾数据出队

	//HAL_Delay(3000);
	/*
	
	  电机转到指定角度
	  激光模块检测到垃圾
	*/
	switch (garbage)
	{
		case'1':motor_setangle(Hazardous);break;										//有害垃圾
		case'2':motor_setangle(Food);break;													//厨余垃圾
		case'3':motor_setangle(Other);break;												//其他垃圾
		case'4':motor_setangle(Recyclable);break;										//可回收垃圾
		default:break;
		
	}
	
	if(laser_distence<MAX_LASER_DISTENCE)																										//假设小于这个值
	{
		HAL_TIM_Base_Stop_IT(&htim9);																						//延时等这个垃圾掉下去,大概1s
		int i=21474847;
		i=i*1;
		while(i)
		{i--;}
		HAL_TIM_Base_Start_IT(&htim9);
		
		HAL_UART_Transmit(&huart1, (uint8_t *)"f", 1, HAL_MAX_DELAY);
		garbage='0';																														//已经处理完这个垃圾
		
		
		sound_detect=1;
		
	}
	
}

//注：每隔一段时间会执行这个函数，间隔时间在period.h中
void warning(void)
{
	//HAL_UART_Transmit(&huart1,(uint8_t *)"in warnning\n",sizeof("in warnning\n"), HAL_MAX_DELAY);
	//	if(usart1_buffer[0]!=0)																																							
	//	{enqueue(&rubbish, usart1_buffer[0]);usart1_buffer[0]=0;}						//如果接收数组有垃圾数据，将垃圾数据入队并清空接收数组，包括‘w'
	
		if(garbage=='w')																											//如果发生’w‘，赋值’0‘，一般这种情况不会发生
		{garbage='0';return;}
			
		if(garbage=='0'||garbage=='w')																				//garbage为’0‘或’w‘，表示准备处理下一个垃圾，则出队一个垃圾
		{dequeue(&rubbish, &garbage);}																				//垃圾数据出队		
		else if(garbage=='1'||garbage=='2'||garbage=='3'||garbage=='4')				//garbage已经是垃圾，则处理垃圾
		{
					/*
				
					电机转到指定角度
					
				 */
					switch (garbage)
					{
						case'1':motor_setangle(Hazardous);break;										//有害垃圾
						case'2':motor_setangle(Food);break;													//厨余垃圾
						case'3':motor_setangle(Other);break;												//其他垃圾
						case'4':motor_setangle(Recyclable);break;										//可回收垃圾
						default:break;
						
					}
					
					motor_setspeed2(900,59999);																								//电机转过去后再运行传送带2
																																							//这段目前可以重复执行，因为重复执行，垃圾桶还是那个位置，电机还是会动
				
				/*
			
				
					激光模块检测到垃圾，传送带2运行一段时间，直到激光模块没有检测到就停止，然后转垃圾桶
					
				*/
				if(laser_distence<MAX_LASER_DISTENCE)																													//假设激光距离小于这个值，代表垃圾要进桶
				{
					
					edge=1;
					
				}
		
				if(edge==1)
				{
					if(laser_distence>MAX_LASER_DISTENCE)																													//假设激光距离小于这个值，代表垃圾要进桶
					{
						HAL_TIM_Base_Stop_IT(&htim9);																						//延时等这个垃圾掉下去,大概1s
						int i=21474847;
						i=i*2;
						while(i)
						{i--;}
						HAL_TIM_Base_Start_IT(&htim9);
						
						if(garbage!='w'&&garbage!='0')
						{HAL_UART_Transmit(&huart1, (uint8_t *)"f", 1, HAL_MAX_DELAY);}								//没有差错就发送’f‘
						garbage='0';																																	//已经处理完这个垃圾
						motor_stop2();
						HAL_TIM_Base_Stop_IT(&htim9);																						//延时等这个垃圾掉下去,大概1s
						if(isQueueEmpty(&rubbish)==false)																				//队列不空
						{
							dequeue(&rubbish, &garbage);																						//垃圾出队
							switch (garbage)
							{
								case'1':motor_setangle(Hazardous);break;										//有害垃圾
								case'2':motor_setangle(Food);break;													//厨余垃圾
								case'3':motor_setangle(Other);break;												//其他垃圾
								case'4':motor_setangle(Recyclable);break;										//可回收垃圾
								default:break;
								
							}
							
							
						}
						i=21474847;
						i=i*4;
						while(i)
						{i--;}
						HAL_TIM_Base_Start_IT(&htim9);
						edge=0;
						//传送带停止，处理下一个垃圾
					}
					
				}
		}
	
}
