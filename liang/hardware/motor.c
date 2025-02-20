#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "usart.h"

// 电机：
// A5-----TIM2_CH1
// A6-----TIM3_CH1
// A7-----TIM3_CH2
// B7-----TIM4_CH1
// B6-----TIM4_CH2					
void motor_setangle(double angle);

void motor_setspeed1(uint16_t speed,uint16_t arr)// A5
{
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_1);
	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_1,speed);
	__HAL_TIM_SetAutoreload(&htim2,arr);

}

// arr本来是19999
void motor_setspeed2(uint16_t speed,uint16_t arr)// A6
{
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,speed);
	__HAL_TIM_SetAutoreload(&htim3,arr);
}

void motor_setspeed3(uint16_t speed)// A7
{
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_2);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,speed);
}

void motor_stop1(void)
{
	HAL_TIM_PWM_Stop(&htim2, TIM_CHANNEL_1);	
}

void motor_stop2(void)
{
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_1);
	
}

void motor_stop3(void)
{
	HAL_TIM_PWM_Stop(&htim3, TIM_CHANNEL_2);
}


// 命令功能:位置模式控制
// 命令格式:地址 +0xFD+ 方向 + 速度+ 加速度 + 脉冲数 + 相对/绝对模式标志多机同步标志 + 校验字节
// 命令返回:地址 + 0xFD + 命令状态 + 校验字节
// 命令示例:发送01 FD 01 05 DC 00 00 00 7D 00 00 00 6B，正确返回 01 FD 02 6B,条件不满足返回 01 FD E2 6B，错误命令返回 01 00 EE 6B
// (条件不满足情况:触发了堵转保护、电机没使能)
// 数据解析:01表示旋转方向为CCW(00表示Cw)，05 DC表示速度为 0x05DC 1500(RPM)，00 表示加速度档位为 0x00 =0，00 00 7D 00 表示脉冲数为 0x00007D00 =32000个，
// 00表示相对位置模式(01表示绝对位置模式)，00表示不启用多机同步(01表示启用)，
// 如果需要多个电机同步开始运动，请参考“多机通讯及同步控制”章节:(16 细分下发送 3200 个脉冲电机旋转一圈，32000 个脉冲表示转 10 圈)
// 电机使能发送01 F3 AB 01 00 6B ，正确返回 01 FD 02 6B,条件不满足返回 01 FD E2 6B，错误命令返回 01 00 EE 6B

void motor_enable()
{
	uint8_t send_data[] = {0x01, 0xF3, 0xAB, 0x01, 0x00, 0x6B};
	HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
	motor_setangle(0);
}

// 1.8度，4细分，800个脉冲转一圈,选择均为绝对位置模式
void motor_setangle(double angle)
{
	
	if(angle==0)
	{
																			// |  速度  |     |      脉冲数      |
	  uint8_t send_data[]={0x01,0xFD,0x01,0x00,0xFA,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
	
	}
	else if(angle==90)
	{
		 uint8_t send_data[]={0x01,0xFD,0x01,0x00,0xFA,0x00,0x00,0x00,0x07,0xB8,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		
	}
	else if(angle==180)
	{
		 uint8_t send_data[]={0x01,0xFD,0x01,0x00,0xFA,0x00,0x00,0x00,0x0F,0x7F,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		
	}
	else if(angle==270)
	{
		 uint8_t send_data[]={0x01,0xFD,0x01,0x00,0xFA,0x00,0x00,0x00,0x17,0x28,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		
	}
	
}

void motor_buttom_test()
{
	static int i=0;
	if(i==0)
	{
		motor_setangle(0);
		i=90;
		return;
	}
	else if(i==90)
	{
		motor_setangle(i);
		i=180;
		return;
	}
	else if(i==180)
	{
		motor_setangle(i);
		i=270;
		return;
	}
	if(i==270)
	{
		motor_setangle(i);
		i=0;
		return;
	}
	
	
}
