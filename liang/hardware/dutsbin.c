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
// 此文件存放垃圾处理的函数
// 普通情况：收到分类数据之后，判断并回传，传送带1停止（一段时间之后重新启动），根据垃圾种类将垃圾桶转到指定位置，在垃圾到达激光模块并被检测到之后，延时一段时间，保证垃圾掉下去，
// 再发送‘f'给视觉

// warning情况：收到’w'进入，传送带1停止，传送带2超低速运行，垃圾桶先转动，运行到激光模块，激光模块就会检测到有垃圾，然后等待垃圾掉下去
// 掉下去后，激光模块检测到没有垃圾，发送‘f’，然后停止一段时间，再出队一个垃圾，先让垃圾桶转过去，再开始运行第二层
// 直到再次被遮挡，重复上述操作，直到存放的数组为空且激光测距为正常，退出该模式
// 
// 
uint8_t below_threshold_count = 0;  																	// 超声波模块记录连续小于阈值的次数
uint16_t idle_count=0;																								// 空闲任务计数，用于计算超声波检测运行的时间
int warnning=0;										// 警告模式标志位
char garbage='0';									// 代表当前垃圾的字符

Queue rubbish;
//  初始化队列
void initQueue(Queue* q) {
    q->front = 0;
    q->rear = -1;
    q->size = 0;
}

//  判断队列是否为空
bool isQueueEmpty(Queue* q) {
    return q->size == 0;
}

//  判断队列是否已满
bool isQueueFull(Queue* q) {
    return q->size == MAX_SIZE;
}

//  入队操作
bool enqueue(Queue* q, char garbage) {
    if (isQueueFull(q))
		{
        
        return false;
    }

    //  循环队列：尾索引需要取模以保持在数组范围内
    q->rear = (q->rear + 1) % MAX_SIZE;
    q->data[q->rear] = garbage;
    q->size++;

    
    return true;
}

//  出队操作
bool dequeue(Queue* q, char* garbage) {
    if (isQueueEmpty(q)) {
       
        return false;
    }

    //  取出队头元素
    *garbage = q->data[q->front];

    //  循环队列：头索引需要取模以保持在数组范围内
    q->front = (q->front + 1) % MAX_SIZE;
    q->size--;

//    HAL_UART_Transmit(&huart2, (uint8_t *)"dequeue",sizeof("dequeue"), HAL_MAX_DELAY);
    return true;
}

// 获取队列中当前元素个数
int getQueueSize(Queue* q) {
    return q->size;
}

// usart1_buffer[0]不为空时调用这个函数
void Start(int mode)
{
	switch(mode)
	{
		case 1:motor_setspeed1(500,19999);motor_setspeed2(500,19999);break;
		case 2:motor_setspeed1(500,19999);motor_setspeed2(500,59999);break;
		default:break;
	}
}

void Stop(int mode)
{
	motor_stop1();
	motor_stop2();
	HAL_TIM_Base_Stop_IT(&htim9);																						// 延时等这个垃圾掉下去,大概2s
	int i=21474847;
	i=i*1;
	while(i)
	{i--;}
	HAL_TIM_Base_Start_IT(&htim9);		
	Start(mode);
}



void StandBy(void)
{
	
		motor_setspeed1(500,19999);
		motor_setspeed2(500,19999);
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
//	
	
}


void normal(void)
{
	motor_stop1();
//	HAL_UART_Transmit(&huart2, (uint8_t *)"normal",sizeof("normal"), HAL_MAX_DELAY);
//	HAL_UART_Transmit(&huart2, &garbage,1, HAL_MAX_DELAY);
	switch (garbage)
	{
		case'1':motor_setangle(Hazardous);Stop(now_mode);now=Hazardous;break;																				// 有害垃圾
		case'2':motor_setangle(Food);Stop(now_mode);now=Food;break;																							// 厨余垃圾
		case'3':motor_setangle(Other);Stop(now_mode);now=Other;break;																						// 其他垃圾
		case'4':motor_setangle(Recyclable);Stop(now_mode);now=Recyclable;break;																				// 可回收垃圾
		default:break;
		
	}
	garbage='0';
	
}

// 注：每隔一段时间会执行这个函数，间隔时间在period.h中
void warning(void)
{
	// HAL_UART_Transmit(&huart1,(uint8_t *)"in warnning\n",sizeof("in warnning\n"), HAL_MAX_DELAY);
	// 	if(usart1_buffer[0]!=0)																																							
	// 	{enqueue(&rubbish, usart1_buffer[0]);usart1_buffer[0]=0;}											// 如果接收数组有垃圾数据，将垃圾数据入队并清空接收数组，包括‘w'
	motor_stop1();
	motor_setspeed2(900,59999);	
//	HAL_UART_Transmit(&huart2, (uint8_t *)"warning",sizeof("warning"), HAL_MAX_DELAY);
//	HAL_UART_Transmit(&huart2, &garbage,1, HAL_MAX_DELAY);
	switch (garbage)							
	{							
		case'1':motor_setangle(Hazardous);Stop(now_mode);now=Hazardous;break;																// 有害垃圾
		case'2':motor_setangle(Food);Stop(now_mode);now=Food;break;																			// 厨余垃圾
		case'3':motor_setangle(Other);Stop(now_mode);now=Other;break;																		// 其他垃圾
		case'4':motor_setangle(Recyclable);Stop(now_mode);now=Recyclable;break;																// 可回收垃圾
		default:break;
		
	}
	garbage='0';	
	
}
