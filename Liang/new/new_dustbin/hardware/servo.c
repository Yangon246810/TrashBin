#include "servo.h"
uint8_t square;// 垃圾面积
uint8_t direction; //夹爪方向
//#000P1500T1000!
//解析：“#”和“!”是固定英文格式。000代表ID（范围0-254），必须为 3位，不足补0。
//比如3号舵机为“003”而不能为“3”。1500代表PWM脉冲宽度调制（P）（范围500-2500），
//1000代表TIME时间(T)
//（范围0-9999），单位ms。
//该指令可以叠加同时控制多个舵机。多个指令同时使用时（2个或2个以上叠加）需要在整
//条指令前后加“{}”，比如：{G0000#000P1602T1000!#001P2500T0000!#002P1500T1000!}

//#000PRAD!
//解析：读取舵机当前位置，返回格式为#000P1500!

//#000PCSD!
//解析:设置舵机启动位置，默认1500，开机自启动范围为0500~2500，成功返回 #OK！

//A0
void Servo_SetAngle1(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_1,Angle / 180 * 2000 + 500);
}

//A1
void Servo_SetAngle2(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_2,Angle / 180 * 2000 + 500);
}


//B10
void Servo_SetAngle3(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_3,Angle / 180 * 2000 + 500);
}

//B11
void Servo_SetAngle4(float Angle)
{
			
		__HAL_TIM_SET_COMPARE(&htim2,TIM_CHANNEL_4,Angle / 180 * 2000 + 500);
}

void Bus_Servo_Set_Angle(uint8_t addr,uint16_t pwm,uint16_t	time)
{
	// 1. 限制范围
    if (addr > 254) addr = 254;
    if (pwm > 2500) pwm = 2500;
    if (time > 9999) time = 9999;

    // 2. 格式化字符串 "#IDPpwmTtime!"
    char cmd[32];
    snprintf(cmd, sizeof(cmd), "#%03dP%04dT%04d!", addr, pwm, time);

    // 3. 发送指令
    HAL_UART_Transmit(&huart2, (uint8_t*)cmd, strlen(cmd), HAL_MAX_DELAY);
	
}


// 读取舵机当前位置
int Bus_Servo_Read_Angle(uint8_t id)
{
    char cmd[16];
    snprintf(cmd, sizeof(cmd), "#%03dPRAD!", id);  // 读取命令

    // 清空接收缓存
    memset(usart2_buffer, 0, sizeof(usart2_buffer));

    // 发送读取命令
    HAL_UART_Transmit(&huart2, (uint8_t *)cmd, strlen(cmd), HAL_MAX_DELAY);

    // 接收舵机返回，例如 #000P1500!
    // 阻塞接收，注意调整长度和超时时间
    my_delay_task(1);

    // 简单校验
    if (usart2_buffer[0] != '#' || usart2_buffer[4] != 'P')
        return -1;

    // 提取 PWM 值
    int pwm = 0;
    sscanf((char *)&usart2_buffer[5], "%d", &pwm);  // 从第5个字节开始读整数

    return pwm;  // 如果你需要返回角度，可以根据 PWM→角度比例转换
}
