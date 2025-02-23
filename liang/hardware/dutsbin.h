#ifndef __dutsbin_H__
#define __dutsbin_H__
#include "main.h"
#include <stdbool.h>
extern int warnning;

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

extern Queue rubbish;
extern char garbage;
extern int sound_detect;
void initQueue(Queue* q);
bool isQueueEmpty(Queue* q);
bool enqueue(Queue* q, char garbage);
int getQueueSize(Queue* q); 
void StandBy(void);
void normal(void);
void warning(void);

#endif
