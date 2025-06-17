#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "usart.h"
#include "motor.h"
#include "string.h"
#include "stm32f4xx_it.h"
#include "task.h"
// 电机：
// A5-----TIM2_CH1
// A6-----TIM3_CH1
// A7-----TIM3_CH2
// B7-----TIM4_CH1
// B6-----TIM4_CH2					

//	通信协议：发：包头+夹/推/平台，夹爪方向，分类（如果分类为未知，夹+松），面积(控制夹爪张开程度的)，坐标（不定长，5）+包尾
//  夹的情况：将坐标弄成最多5个点存入结构体数组中，然后可能要设置已经发送指令标志位
//  推的情况：到达坐标位置和上面一样，夹爪不张开，下放后移动一段距离
//  倒的情况：挡板打开，云台转过并倾倒

//  回传：包头+满载或满载解除/跳出待机/ok（到达最后一个坐标的上方）+包尾->视觉下一轮检测	


// 命令功能:位置模式控制
// 命令格式:地址 +0xFD+ 方向 + 速度+ 加速度 + 脉冲数 + 相对/绝对模式标志多机同步标志 + 校验字节
// 命令返回:地址 + 0xFD + 命令状态 + 校验字节
// 命令示例:发送01 FD | 01 | 05 DC | 00 | 00 00 7D 00 | 00 | 00 6B，正确返回 01 FD 02 6B,条件不满足返回 01 FD E2 6B，错误命令返回 01 00 EE 6B
// (条件不满足情况:触发了堵转保护、电机没使能)
// 数据解析:01表示旋转方向为CCW(00表示Cw)，05 DC表示速度为 0x05DC 1500(RPM)，00 表示加速度档位为 0x00 =0，00 00 7D 00 表示脉冲数为 0x00007D00 =32000个，
// 00表示相对位置模式(01表示绝对位置模式)，00表示不启用多机同步(01表示启用)，
// 如果需要多个电机同步开始运动，请参考“多机通讯及同步控制”章节:(16 细分下发送 3200 个脉冲电机旋转一圈，32000 个脉冲表示转 10 圈)

// 电机使能发送01 F3 AB 01 00 6B ，正确返回 01 FD 02 6B,条件不满足返回 01 FD E2 6B，错误命令返回 01 00 EE 6B


//命令功能：读取电机状态标志位
//命令格式：地址 + 0x3A + 校验字节
//命令返回：地址 + 0x3A + 状态标志+ 校验字节
// 状态标志&0x02=true,则电机到位

Point Points[5];
volatile uint8_t motor_wait_state=0;   //等待到位标志位

void motor_enable(UART_HandleTypeDef * huart)
{
	uint8_t send_data[] = {0x01, 0xF3, 0xAB, 0x01, 0x00, 0x6B};
	HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
	send_data[0]=0x02;
	HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
	send_data[0]=0x03;
	HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
	send_data[0]=0x04;
	HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
}

//电机设定点位，发送成功返回1，否则返回0
int motor_set_point(UART_HandleTypeDef * huart,uint8_t dir,uint16_t speed,uint32_t vel,uint8_t acc,uint8_t abs,uint8_t addr)
{
	 uint8_t send_data[13];
    
    send_data[0]  = addr;     // 地址
		send_data[1]  = 0xFD;     // 命令字
		send_data[2]  = dir;      // 方向（0=CW, 1=CCW）

		send_data[3]  = (speed >> 8) & 0xFF;  // speed 高字节（大端）
		send_data[4]  = speed & 0xFF;         // speed 低字节

		send_data[5]  = acc;      // 加速度

		send_data[6]  = (vel >> 24) & 0xFF;
		send_data[7]  = (vel >> 16) & 0xFF;
		send_data[8]  = (vel >> 8) & 0xFF;
		send_data[9]  = vel & 0xFF;

		send_data[10] = abs;      // 相对(0) or 绝对(1)模式
		send_data[11] = 0x00;     // 不启用多机同步
		send_data[12] = 0x6B;     // 固定校验字节

    HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
		my_delay_task(1);
//		memset(usart3_buffer,0,256);																					//将接收数组清零，防止误判回传信号
		if(usart3_buffer[0]==addr&&usart3_buffer[1]==0xFD&&usart3_buffer[2]==0x02&&usart3_buffer[3]==0x6B)
		{
			return 1;
			memset(usart3_buffer,0,32);																					//将接收数组清零，防止误判回传信号
		}
		else
			return 0;
}

//测试速度的
void motor_speed_test(UART_HandleTypeDef * huart,uint8_t addr)
{
	
	uint8_t send_data[] = {0x01,0xFD,0x01,0x00,0x64,0x00,0x00,0x00,0x31,0x31,0x00,0x00,0x6B};
	send_data[0]=addr;
	HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
	my_delay_task(2);
	motor_wait_state=0; 				//发送时把到达状态标志位置零
	
}

// 等待电机到位的函数
uint8_t wait_motor_arrive(UART_HandleTypeDef *huart,uint8_t usart_buffer[],uint8_t addr)
{
	  if(motor_wait_state==1)		
		{
			return 1;
			
		}
    uint8_t send_data[] = {0x01 ,0x3A ,0x6B};
		send_data[0]=addr;
    HAL_UART_Transmit(huart, send_data, sizeof(send_data), HAL_MAX_DELAY);
		my_delay_task(1);																											//加这个是因为在同一函数中判断，避免id号混乱
		if (usart_buffer[0] == addr && usart_buffer[1] == 0x3A)
		{
			
				// 检查状态标志位
				if (usart_buffer[2] & 0x02)
				{
					memset(usart_buffer,0x00,30);
					usart_sendstring(huarts[5],"in\n");
//					HAL_UART_Transmit(&huart3, (uint8_t *)"ok", sizeof("ok"), HAL_MAX_DELAY);
					
            return 1; // 到位
				}
		}
												
		return 0;
   
}
//这样用：
//	if(first_state==0)
//	{
//	motor_speed_test(huarts[6]);
//		first_state=1;
//	}
//	my_delay_task(5);
//	if(wait_motor_arrive(huarts[6],usart6_buffer)==1)
//	{
//		motor_speed_test(huarts[6]);
//		
//	}
