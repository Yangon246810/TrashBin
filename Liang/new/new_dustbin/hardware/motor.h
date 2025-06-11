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

extern volatile uint8_t motor_wait_state;
void motor_enable(UART_HandleTypeDef * huart);
void motor_speed_test(UART_HandleTypeDef * huart,uint8_t addr);
uint8_t wait_motor_arrive(UART_HandleTypeDef *huart,uint8_t usart_buffer[],uint8_t addr);
int motor_set_point(UART_HandleTypeDef * huart,uint8_t dir,uint16_t speed,uint32_t vel,uint8_t acc,uint8_t abs,uint8_t addr);
#endif
