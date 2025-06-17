#ifndef __control_H__
#define __control_H__
#include "main.h"

typedef struct
{
    uint8_t run;                  //运行标记，0不运行，1运行
    uint16_t timer;                //计时器，会一直倒数到0，之后归位
    uint16_t itvtime;              //计时器默认值，单位:ms
    void (*taskhood)(void);     //任务函数指针
}TASK_ITEM;

void Task_Item_init(TASK_ITEM *item,uint16_t itvtime,void (*taskhood)(void));//任务初始化函数
void TaskRemarks(void);             //任务标记函数
void TaskProcess(void);             //任务执行函数
void Genshin_Start(void);                //系统所有的初始化
void data_init(void);               //数据的初始化
void Vofa_data(float data1, float data2, float data3, float data4, float data5, float data6);
int my_abs(int x);
void send_num(UART_HandleTypeDef * huart,uint16_t num);
/***************************************************************************
 * 任务清单
 * 当前任务量：TASKS_MAX
***************************************************************************/
typedef enum
{
		TASK_RUN,		
		TASK_SOUND,
		TASK_UART,
		TASK_OLED,
		TASK_VISION,
		TASK_LASER,

		TASKS_MAX
}TASK_LIST;


#endif
