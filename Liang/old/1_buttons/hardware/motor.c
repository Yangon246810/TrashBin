#include "main.h"
#include "stm32_hal_legacy.h"
#include "tim.h"
#include "usart.h"
#include "task.h"
#include "laser.h"
#include "fulldetect.h"
#include "control.h"
#include "dutsbin.h"
#include "init.h"
// 电机：
// A5-----TIM2_CH1
// A6-----TIM3_CH1
// A7-----TIM3_CH2
// B7-----TIM4_CH1
// B6-----TIM4_CH2					
void motor_setangle(double angle);

void motor_setspeed1(uint16_t speed,uint16_t arr,int dir)// A5
{
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_1);
//	HAL_UART_Transmit(&huart2, (uint8_t *)"motor_setspeed1",sizeof("motor_setspeed1"), HAL_MAX_DELAY);
	__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_1,speed);
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_8,dir);
	__HAL_TIM_SetAutoreload(&htim2,arr);

}


// arr本来是19999
void motor_setspeed2(uint16_t speed,uint32_t arr,int dir)// A6
{
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_1);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_1,speed);
	HAL_GPIO_WritePin(GPIOC,GPIO_PIN_9,dir);
	__HAL_TIM_SetAutoreload(&htim3,arr);
}

void motor_setspeed3(uint16_t speed)// A7
{
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_2);
	__HAL_TIM_SET_COMPARE(&htim3,TIM_CHANNEL_2,speed);
}

void motor_stop1(void)
{
//	HAL_UART_Tra0mit(&huart2, (uint8_t *)"motor_stop1",sizeof("motor_stop1"), HAL_MAX_DELAY);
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

uint8_t wait_motor_arrive(int time,int second);
// 1.8度，4细分，800个脉冲转一圈,选择均为绝对位置模式
void motor_setangle(double angle)
{
	
	if(angle==0)
	{
																			// |  速度  |     |      脉冲数      |
	  uint8_t send_data[]={0x01,0xFD,0x01,0x01,0x2A,0x00,0x00,0x00,0x00,0x00,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
	
	}
	else if(angle==90)
	{
		 uint8_t send_data[]={0x01,0xFD,0x01,0x01,0x2A,0x00,0x00,0x00,0x07,0xB8,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		
	}
	else if(angle==180)
	{
		 uint8_t send_data[]={0x01,0xFD,0x01,0x01,0x2A,0x00,0x00,0x00,0x0F,0x7F,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		
	}
	else if(angle==270)
	{
		 uint8_t send_data[]={0x01,0xFD,0x01,0x01,0x2A,0x00,0x00,0x00,0x17,0x28,0x01,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		
	}
	
}

//相对位置模式转动垃圾桶,此方法下，只有逆时针90度，顺时针90度和180度
void motor_setangle_relatively(int now,int next)
{
	if((next-now)==180||(next-now)==-180)//旋转180度
	{
		uint8_t send_data[]={0x01,0xFD,0x01,0x00,0xC8,0x00,0x00,0x00,0x0F,0x7F,0x00,0x00,0x6B};
//		HAL_UART_Transmit(&huart1, (uint8_t *)"180\n",sizeof("180\n"), HAL_MAX_DELAY);
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		motor_stop2();
		HAL_TIM_Base_Stop_IT(&htim9);																						// 延时等这个垃圾掉下去,大概2s
		
//		int i=21474847;
//		i=i*3;
//		while(i)
//		{i--;}
		motor_wait_state=0;
		while(wait_motor_arrive(msecond,second)==0);
		HAL_TIM_Base_Start_IT(&htim9);		

	}
	else if((next-now)==-90||(next-now)==270)//逆时针旋转90度
	{
		uint8_t send_data[]={0x01,0xFD,0x00,0x00,0xC8,0x00,0x00,0x00,0x07,0xB8,0x00,0x00,0x6B};
//		HAL_UART_Transmit(&huart1, (uint8_t *)"nishizhen\n",sizeof("nishizhen\n"), HAL_MAX_DELAY);
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		motor_stop2();
		HAL_TIM_Base_Stop_IT(&htim9);																						// 延时等这个垃圾掉下去,大概2s
		
//		int i=21474847;
//		i=i*2;
//		while(i)
//		{i--;}	
		motor_wait_state=0;
		while(wait_motor_arrive(msecond,second)==0);
		HAL_TIM_Base_Start_IT(&htim9);		
	}
	else if((next-now)==90||(next-now)==-270)//顺时针旋转90度
	{
		uint8_t send_data[]={0x01,0xFD,0x01,0x00,0xC8,0x00,0x00,0x00,0x07,0xB8,0x00,0x00,0x6B};
//		HAL_UART_Transmit(&huart1, (uint8_t *)"shunshizhen\n",sizeof("shunshizhen\n"), HAL_MAX_DELAY);
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
		motor_stop2();
		HAL_TIM_Base_Stop_IT(&htim9);																						// 延时等这个垃圾掉下去,大概2s
		
//		int i=21474847;
//		i=i*2;
//		while(i)
//		{i--;}	
		motor_wait_state=0;
		while(wait_motor_arrive(msecond,second)==0);
		HAL_TIM_Base_Start_IT(&htim9);	
		
	}
	else
	{
//		HAL_UART_Transmit(&huart1, (uint8_t *)"none\n",sizeof("none\n"), HAL_MAX_DELAY);
	}
	
}

void buttom_motor_set_angle(int angletype)
{
	if(angletype==1)
	{
		uint8_t send_data[]={0x01,0xFD,0x00,0x00,0x28,0x00,0x00,0x00,0x06,0x7D,0x00,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
	}
	else if(angletype==2)
	{
		uint8_t send_data[]={0x01,0xFD,0x00,0x00,0x64,0x00,0x00,0x00,0x01,0x3D,0x00,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
	}
	else if(angletype==3)
	{
		uint8_t send_data[]={0x01,0xFD,0x00,0x00,0x32,0x00,0x00,0x00,0x00,0x32,0x00,0x00,0x6B};
		HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
	}
	
	HAL_TIM_Base_Stop_IT(&htim9);																						// 延时等这个垃圾掉下去,大概2s
		
//		int i=21474847;
//		i=i*2;
//		while(i)
//		{i--;}	
	motor_wait_state=0;
	while(wait_motor_arrive(msecond,second)==0)
	{
		if(det==0)																					//正在检测满载
		{
			#if(USE_LASER)
			laser_run();
		if(laser_distence<min_laser_distence&&laser_distence!=0)
		{min_laser_distence=laser_distence;}
		#endif
//				 HAL_UART_Transmit(&huart2, (uint8_t *)"detect",sizeof("detect"), HAL_MAX_DELAY);
		Vofa_data(laser_distence, below_threshold_count,0,0,0,MAX_LASER_DISTENCE);
		if(laser_distence<MAX_LASER_DISTENCE)														// 进入满载模式,其它所有任务停止
		{
				below_threshold_count++;
				if (below_threshold_count >= SAMPLE_COUNT)									//检测距离小于正常值的次数超过一定值
				{full=1;putter_count=0;below_threshold_count = 0;HAL_TIM_Base_Start_IT(&htim9);return;} 				  // 重置计数器
					
		}
		else 
		{below_threshold_count = 0;}  				
		
	}
	else
	{Vofa_data(300,0,0,0,0,MAX_LASER_DISTENCE);}
		
		
		
	}
	int i=21474847/2;
		while(i)
		{i--;}	
	HAL_TIM_Base_Start_IT(&htim9);	
}

int my_abs(int x)
{
    return (x < 0) ? -x : x;
}

//命令功能：读取电机状态标志位
//命令格式：地址 + 0x3A + 校验字节
//命令返回：地址 + 0x3A + 状态标志+ 校验字节
// 状态标志&0x02=true,则电机到位
uint8_t wait_motor_arrive(int time,int second)
{
	  static int last_time=0;
		static int last_second=0;
		static int first_call=0;
	
		if(first_call==0)
		{
			last_time=time;
			last_second=second;
			first_call=1;
		}
	
		if(my_abs(time-last_time)>=30)
		{
			uint8_t send_data[] = {0x01 ,0x3A ,0x6B};
			HAL_UART_Transmit(&huart6, send_data, sizeof(send_data), HAL_MAX_DELAY);
			last_time=time;
		}
   
		if(my_abs(second-last_second)>=3||motor_wait_state==1)
		{
			last_time=time;
			last_second=second;
			first_call=0;
			return 1;
			
		}
		else
		{	
			
			return 0;
		}
}


// 命令功能：速度模式控制
//命令格式：地址 + 0xF6 + 方向 + 速度 + 加速度 + 多机同步标志 + 校验字节
//命令返回：地址 + 0xF6 + 命令状态 + 校验字节
//命令示例：发送01 F6 01 05 DC 0A 00 6B，命令正确返回01 F6 02 6B，条件不满
//足返回01 F6 E2 6B，错误命令返回01 00 EE 6B
//（条件不满足情况：触发了堵转保护、电机没使能）
//数据解析：01表示旋转方向为CCW（00表示CW），05 DC表示速度为0x05DC =
// 1500(RPM)，0A 表示加速度档位为0x0A=10，00表示不启用多机同步（01表示启用），
//如果需要多个电机同步开始运动，请参考“多机通讯及同步控制”章节；
void set_val()
{
    uint8_t stop_cmd[] = { 0x01, 0xF6, 0x01, 0x05, 0xDC,0x0A,0x00,0x6B }; 
    HAL_UART_Transmit(&huart6, stop_cmd, sizeof(stop_cmd), HAL_MAX_DELAY);
}


// 命令功能：立即停止
//命令格式：地址 + 0xFE + 0x98 + 多机同步标志 + 校验字节
//命令返回：地址 + 0xFE + 命令状态 + 校验字节
//命令示例：发送01 FE 98 00 6B，正确返回01 FE 02 6B，条件不满足返回01 FE E2
// 6B，错误命令返回01 00 EE 6B
// 37
//（条件不满足情况：触发了堵转保护、电机没使能）
//数据解析：让电机立即停止转动（紧急刹车），可用于速度模式和位置模式都可以。
void send_stop_command()
{
    uint8_t stop_cmd[] = { 0x01, 0xFE, 0x98, 0x00, 0x6B };  // 立即停止命令
    HAL_UART_Transmit(&huart6, stop_cmd, sizeof(stop_cmd), HAL_MAX_DELAY);  // 发送命令
}