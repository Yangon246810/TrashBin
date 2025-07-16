#ifndef __dutsbin_H__
#define __dutsbin_H__
#include "main.h"
#include <stdbool.h>

extern int isfinish;
#define 	SAMPLE_COUNT 					25 																		// 激光模块连续采样次数	
#define MAX_SIZE 		100  			//  队列的最大容量

#define Recyclable 	0				//  可回收垃圾
#define Hazardous  	90				//  有害垃圾
#define Food  		 	180				//  有害垃圾
#define Other			 	270				//  有害垃圾

//  队列结构体
typedef struct
{
    char data[MAX_SIZE];  //  队列数据数组，存放垃圾类型（如'a', 'b'等）
    int front;            //  队列头索引
    int rear;             //  队列尾索引
    int size;             //  队列当前大小
} Queue;
typedef struct rubbish
{
    int number;//垃圾编号
		uint8_t type;//垃圾种类
		int finish;//是否处理完成
		int detect;
		struct rubbish * next;//下一个垃圾
} rubbish_num;

int get_num(uint8_t c);
extern rubbish_num *head;
extern uint8_t rubbishnum;
extern char garbage;
extern uint16_t idle_count;
extern uint8_t below_threshold_count;
extern int first;
extern uint8_t below_threshold_count;
void enqueue(rubbish_num **head, int number,uint8_t type);
void dequeue(rubbish_num **head, int number);
void clear_rubbish_queue(rubbish_num **head);
void initQueue(Queue* q);


 
void StandBy(void);
void normal(void);
void warning(void);
void Full_Detect(void);
#endif
