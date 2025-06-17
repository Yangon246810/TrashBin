#include "main.h"
#include "tim.h"
#include "control.h"
#include "usart.h"
#include "task.h"
#include "period.h"
#include <string.h>
#include <stdio.h>



//添加或删除任务须修改：
//TimeList周期数组；
//(*TaskList[TASKS_MAX])函数指针数组；
//tim.h添加任务周期；
//位于control.h的TASK_LIST结构体按顺序加上任务名字;
//任务顺序必须保持一致；


void (*TaskList[TASKS_MAX])(void)=
{ //这里名字是函数名
			task_run,
			task_sound,
			task_uart,
			task_oled,
			task_vision,
			task_laser,
};

uint16_t TimeList[TASKS_MAX]={    //要规划线程时间的话在 period.h 中先写个宏定义
        
	task_run_period, 	  
	task_sound_period,
	task_uart_period,  
	task_oled_period,
	task_vision_period,
	task_laser_period,
};
/***************************************************************************
 * 一些全局的定义
 * task item：任务项目
***************************************************************************/
static TASK_ITEM TaskItem[TASKS_MAX];

/***************************************************************************
 * 任务标记函数
 * 这个函数放在定时中断里面，中断周期设置为1ms
***************************************************************************/
void TaskRemarks(void)
{
    uint8_t i;
    for(i=0;i<TASKS_MAX;i++)
    {
        if(TaskItem[i].timer > 0)
        {
            TaskItem[i].timer--;
            if(TaskItem[i].timer==0)
            {
                TaskItem[i].timer=TaskItem[i].itvtime;
                TaskItem[i].run=1;
            }
        }
    }
}
/***************************************************************************
 * 任务执行函数
 * 这个函数直接放在while（1）里面
***************************************************************************/
void TaskProcess(void)
{
    uint8_t i;
    for(i=0;i<TASKS_MAX;i++)
    {
        if(TaskItem[i].run)
        {
            TaskItem[i].taskhood();
            TaskItem[i].run=0;
        }
    }
}


/***************************************************************************
 * 数据的初始化（包括任务机制的初始化）
 * 可以与UART一起配合用来监视数据变化
***************************************************************************/
void Task_Item_init(TASK_ITEM *item,uint16_t itvtime,void (*taskhood)(void))
{
    item->itvtime=itvtime;
    item->timer=itvtime;
    item->run=0;
    item->taskhood=taskhood;
}
void data_init()
{
    //任务机制的初始化
    uint8_t i;
    for(i=0;i<TASKS_MAX;i++)
    {
        Task_Item_init(&TaskItem[i], TimeList[i], TaskList[i]);
    }
}


void Vofa_data(float data1, float data2, float data3, float data4, float data5, float data6)
{
    float tempFloat[6];        // 临时存储浮点数据的数组
    uint8_t tempData[28];      // 用于传输的字节缓冲区

    // 填充浮点数据
    tempFloat[0] = data1;
    tempFloat[1] = data2;
    tempFloat[2] = data3;
    tempFloat[3] = data4;
    tempFloat[4] = data5;
    tempFloat[5] = data6;

    // 将浮点数组拷贝到字节缓冲区
    memcpy(tempData, (uint8_t *)tempFloat, sizeof(tempFloat));

    // 添加结尾的特殊校验位
    tempData[24] = 0x00;
    tempData[25] = 0x00;
    tempData[26] = 0x80;
    tempData[27] = 0x7f;

    // 通过 UART 发送数据
    HAL_UART_Transmit(&huart2, tempData, sizeof(tempData), HAL_MAX_DELAY);
}


int my_abs(int x)
{
    return (x < 0) ? -x : x;
}

void send_num(UART_HandleTypeDef * huart,uint16_t num)
{
	
	char buf[8];  // 最多 5 位数 + '\0'，预留到 8 字节更安全

	sprintf(buf, "%u", num);  // 将无符号整数转换为字符串
	HAL_UART_Transmit(huart, (uint8_t *)buf, strlen(buf), HAL_MAX_DELAY);
	
}