#ifndef __motor_H__
#define __motor_H__
#include "main.h"


//点的结构体
typedef struct
{
    float x_axis;              //输入信号频率
    float y_axis;     				 //截止频率
    int finish;
}Point;


void motor_enable(UART_HandleTypeDef * huart);

#endif
