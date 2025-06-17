#include "servo.h"
uint8_t square;// 垃圾面积
uint8_t direction; //夹爪方向


uint16_t angle_0;
uint16_t angle_1;
uint16_t angle_2;


PID_Controller servo_pid = {
    .Kp = 2.0f,
    .Ki = 0.01f,
    .Kd = 0.1f,
    .prev_error = 0,
    .integral = 0,
    .output_max = 100,
    .output_min = -100
};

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
//		usart_sendstring(huarts[1],cmd);
    // 3. 发送指令
    HAL_UART_Transmit(&huart2, (uint8_t*)cmd, strlen(cmd), HAL_MAX_DELAY);
	
}


// 读取舵机当前位置
void Bus_Servo_Read_Angle(uint8_t id)
{
    char cmd[16];
    snprintf(cmd, sizeof(cmd), "#%03dPRAD!", id);  // 读取命令

    // 发送读取命令
//		memset(usart2_buffer,0,32);
    HAL_UART_Transmit(&huart2, (uint8_t *)cmd, strlen(cmd), HAL_MAX_DELAY);
		
}


void servo_stop(uint8_t id)
{
    char cmd[16];
    
    // 构造命令字符串，格式为 #<ID>PDPT！
    // ID 使用 3 位数字，不足补零
    sprintf(cmd, "#%03dPDPT!", id);

    // 通过串口发送命令字符串（使用你自己的串口发送函数）
    HAL_UART_Transmit(&huart2, (uint8_t *)cmd, strlen(cmd), HAL_MAX_DELAY);
}

//pid计算
float PID_Compute(PID_Controller *pid, float target, float current)
{
    float error = target - current;
    pid->integral += error;
    float derivative = error - pid->prev_error;

    float output = pid->Kp * error + pid->Ki * pid->integral + pid->Kd * derivative;

    // 限幅
    if (output > pid->output_max) output = pid->output_max;
    if (output < pid->output_min) output = pid->output_min;

    pid->prev_error = error;

    return output;
}


//控制舵机的
void Control_Servo_To_Target(uint8_t id, float target_angle, float current_angle)
{
    float output = PID_Compute(&servo_pid, target_angle, current_angle);

    // 输出控制命令，比如设置新的角度（可以理解为步进调节）
    // 你可以通过output调节角度速度、步长、或者 PWM 占空比
    float next_angle = current_angle + output;

    // 限幅（假设舵机角度在0~1000编码值之间）
    if (next_angle > 2500) next_angle = 2500;
    if (next_angle < 500)    next_angle = 500;

    Bus_Servo_Set_Angle(id, (uint16_t)next_angle, 50);  // 速度设置为50
}