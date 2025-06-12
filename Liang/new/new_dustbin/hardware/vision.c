#include "vision.h"
#include "motor.h"
#include "string.h"
#include "usart.h"
#include <stdio.h>
#include "control.h"
DataPacket packets[MAX_PACKETS];
TaskRunner_t task_runners[MAX_PACKETS];//真正要用的是这个
uint8_t packet_count = 0;
TaskRunner_t *now_pack;
int task_count = 0;
int now_read_angle=0;
//测试数据 FE 01 CD CC 4C 3E 00 00 00 3F 02 9A 99 99 3E CD CC CC 3D CD CC 4C 3E CD CC CC 3E 00 00 00 3F FF
//.action = ACTION_THROW,
//        .depth = 0.2,
//        .direction = 0.5,
//        .type = TYPE_HARMFUL,
//        .width = 0.3,
//        .start = {0.1, 0.2},
//        .end = {0.4, 0.5},

//发送字符串函数
void usart_sendstring(UART_HandleTypeDef *huart,char *str)
{
	 HAL_UART_Transmit(huart, (uint8_t *)str, strlen(str), HAL_MAX_DELAY);
}

// 整数转换为字符串
char int_to_str(int num)
{		 char str_buf;
    sprintf(&str_buf, "%d", num);
		return str_buf;
}

// 浮点数转换为字符串，保留两位小数
char float_to_str(float num)
{		char str_buf;
    sprintf(&str_buf, "%.2f", num);
		return str_buf;
}

// ----------------- 解析单个数据包 -------------------
int parse_data_packet(uint8_t *buf, size_t len, DataPacket *pkt)
{
    if (len < (1 + 4 + 4 + 1 + 4 + 4 * 4)) return -1; // 最小包体长度校验
	
    size_t pos = 0;
    pkt->action = buf[pos++];

    memcpy((void*)&pkt->depth, &buf[pos], sizeof(float));
    pos += sizeof(float);

    memcpy((void*)&pkt->direction, &buf[pos], sizeof(float));
    pos += sizeof(float);

    pkt->type = buf[pos++];

    memcpy((void*)&pkt->width, &buf[pos], sizeof(float));
    pos += sizeof(float);

    for (uint8_t i = 0; i < 2; i++) {
        memcpy((void*)&pkt->coords[i][0], &buf[pos], sizeof(float));
        pos += sizeof(float);
        memcpy((void*)&pkt->coords[i][1], &buf[pos], sizeof(float));
        pos += sizeof(float);
    }

    return 0;
}

// ----------------- 从缓冲区提取所有合法包 -------------------
//接收数据的缓冲区
//缓冲区buffer中当前有效数据的长度
//结构体数组，用来存放解析成功的数据包
//packets数组最大能存放的数据包数量
int extract_packets(uint8_t *buffer, size_t *len, DataPacket *packets, int max_packets)
{
    size_t pos = 0;
    int count = 0;

    while (pos < *len && count < max_packets)
    {
        // 找包头
        while (pos < *len && buffer[pos] != 0xFE) pos++;
        if (pos >= *len) break;

        // 找包尾
        size_t end_pos = pos + 1;
        while (end_pos < *len && buffer[end_pos] != 0xFF) end_pos++;
        if (end_pos >= *len) break;  // 包尾没找到，等待更多数据

        size_t packet_len = end_pos - pos + 1;
        size_t data_len = packet_len - 2;  // 去掉包头包尾

        // 解析包体
        if (parse_data_packet(&buffer[pos + 1], data_len, &packets[count]) == 0)
					{
							count++;

							if (end_pos + 1 < *len) {
									size_t new_len = *len - (end_pos + 1);
									// 手动复制剩余数据到缓冲区起始位置
									for (size_t i = 0; i < new_len; i++) {
											buffer[i] = buffer[end_pos + 1 + i];
									}
									*len = new_len;  // 更新剩余长度
							} else {
									*len = 0;  // 没有剩余数据，清空长度
							}
							pos = 0; // 重置扫描位置，继续扫描
					}
					else
					{
							pos++; // 解析失败，跳过当前包头，继续找
					}
    }
    return count;
}


                           

//回传函数,表明回传给视觉的状态
void Send_Feedback(UART_HandleTypeDef *huart, FeedBack status)
{
    uint8_t packet[3];
    packet[0] = 0xFE;          // 包头
    packet[1] = (uint8_t)status; // 状态码
    packet[2] = 0xFF;          // 包尾

    HAL_UART_Transmit(huart, packet, sizeof(packet), HAL_MAX_DELAY);
}


//夹取
void action_throw(void)
{
	
		static int i_1=0;
		if(now_pack->state==TASK_START||now_pack->state==TASK_MOVE_TO_START)		//开始执行任务
		{
			now_pack->state=TASK_MOVE_TO_START;																		//置状态为“移动到起点”
//			usart_sendstring(huarts[5],"move to start");
			if(now_pack->active==0)																								//任务未执行，只发送一次防止持续发送
			{
				motor_set_point(huarts[3],1,250,1500,0,0,2);																																	//这里是机械夹移动到起点,可以顺便调整舵机的方向和夹爪张开程度
				usart_sendstring(huarts[5],"move to start-send message");
				now_pack->active=1;
				

			}
			my_delay_task(5);																											//延时，防止信号粘滞
			if(/*wait_motor_arrive(huarts[3],usart3_buffer,0x01)&&*/wait_motor_arrive(huarts[3],usart3_buffer,0x02))
			{
				usart_sendstring(huarts[5],"move to start->adjust direction");
				now_pack->state=TASK_ADJUST_DIRECTION;															//到达起点，进入下一个状态
				i_1=0;
				now_pack->active=0;
			}
			else 
			{
				usart_sendstring(huarts[5],"move to start-waiting for response\n");
				return;
			}
		
		}
		else if(now_pack->state==TASK_ADJUST_DIRECTION)													//伸出，夹取
		{
			
			now_read_angle=0;
			
			if(my_abs(600-angle_0)>50)																					// 相差大直接粗调														
			{
				Bus_Servo_Set_Angle(0, 600, 50);
			
			}
			else if(my_abs(600-angle_0)>15&&my_abs(600-angle_0)<50)																			// 相差小用pid微调														
			{
				
				Control_Servo_To_Target(0,600, angle_0);

				usart_sendstring(huarts[5], "adjust direction-waiting for response:");
				send_num(huarts[5], angle_0);
				return;
			}
			else																																	//舵机已经到达指定角度，表示已经夹到了																				
			{
				servo_stop(0);
				usart_sendstring(huarts[5],"adjust direction->grab or push");
				now_pack->state=TASK_GRAB_OR_PUSH;
				i_1=0;
				
			}
									
		}
		else if(now_pack->state==TASK_GRAB_OR_PUSH)															//收缩
		{
			now_read_angle=1;
			
			if(my_abs(1232-angle_1)>50)																					// 相差大直接粗调														
			{
				Bus_Servo_Set_Angle(1, 1232, 50);
			
			}
			else if(my_abs(angle_1-1232)>15&&my_abs(1232-angle_1)<50)																			
			{
				
				usart_sendstring(huarts[5],"grab or push-waiting for response:");
				Control_Servo_To_Target(1,1232, angle_1);

				send_num(huarts[5], angle_1);
				return;
					return;
			}
			else//已经缩了			
			{
				usart_sendstring(huarts[5],"grab or push->move to end ");
				now_pack->state=TASK_MOVE_TO_END;
				now_pack->active=0;
			}

		}
		else if(now_pack->state==TASK_MOVE_TO_END)															//移动到终点
		{
			
			if(now_pack->active==0)		//未发送成功																						//任务未执行，只发送一次防止持续发送
			{
				motor_set_point(huarts[3],1,250,1500,0,0,2);																																		//这里是机械夹移动到终点
				usart_sendstring(huarts[5],"move to end-sending message");
				now_pack->active=1;
				return;				
			}
			my_delay_task(5);																											//延时，防止信号粘滞
			if(/*wait_motor_arrive(huarts[3],usart3_buffer,0x01)&&*/wait_motor_arrive(huarts[3],usart3_buffer,0x02))
			{				
				now_pack->state=TASK_RELEASE;																				//到达终点，进入下一个状态		
				usart_sendstring(huarts[5],"move to end->release");
				i_1=0;
				now_pack->active=0;
			}
			else 
			{
				usart_sendstring(huarts[5],"move to end-waiting for response");
				return;
			}
		}
		else if(now_pack->state==TASK_RELEASE)																	//释放垃圾
		{
			Bus_Servo_Read_Angle(0);
			if(my_abs(angle_0-1232)>10)											
			{
				usart_sendstring(huarts[5],"release-waiting for response");
				
				if( angle_0>1232)																							//此时舵机角度仍大于目标角度
				{
					Bus_Servo_Set_Angle(0,1232-(i_1++),50);
				}
				else if( angle_0<1232)
				{
					
					Bus_Servo_Set_Angle(0,1232+(i_1++),50);
					
				}
				return;
			}			
			else//已经缩了
			{
				
				now_pack->state=TASK_FINISH;
				now_pack->active=0;
				i_1=0;
				usart_sendstring(huarts[5],"release->finish");
			}
				
		}
		else if(now_pack->state==TASK_FINISH)	//结束，发送ok
		{
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
				usart_sendstring(huarts[5],"have finished");	
				now_pack->pkt->finish=1;									//这个已经分类结束
				Send_Feedback(huarts[1], FEEDBACK_FINISH);
				now_pack->active=0;
			}
		}
}


//倒
//操作为同步带电机按数据包转指定位置，然后丝杆电机打开挡板。
void action_grab(void)
{
	
	
}

//推
void action_push(void)
{
	
	
}



