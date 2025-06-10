#include "vision.h"
#include "motor.h"
#include "string.h"
#include "usart.h"
DataPacket packets[MAX_PACKETS];
TaskRunner_t task_runners[MAX_PACKETS];//真正要用的是这个
uint8_t packet_count = 0;
TaskRunner_t *now_pack;
int task_count = 0;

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
		if(now_pack->state==TASK_START||now_pack->state==TASK_MOVE_TO_START)		//开始执行任务
		{
			now_pack->state=TASK_MOVE_TO_START;																		//置状态为“移动到起点”
			
			if(/*int motor_set_point(UART_HandleTypeDef * huart,uint8_t dir,uint8_t speed,uint16_t vel,uint8_t acc,uint8_t abs,uint8_t addr)==0*/now_pack->active==0)		//未发送成功																						//任务未执行，只发送一次防止持续发送
			{
																																						//这里是机械夹移动到起点,可以顺便调整舵机的方向和夹爪张开程度
				return;
				
				
			}
			my_delay_task(5);																											//延时，防止信号粘滞
			if(wait_motor_arrive(huarts[3],usart3_buffer,0x01)&&wait_motor_arrive(huarts[3],usart6_buffer,0x02))
			{
				
				now_pack->state=TASK_ADJUST_DIRECTION;															//到达起点，进入下一个状态
				now_pack->active=0;																									//更新状态为未完成
			}
			else 
				return;
		
		}
		else if(now_pack->state==TASK_ADJUST_DIRECTION)													//伸出，夹取
		{
			if(Bus_Servo_Read_Angle(0)!=1232)																			//没有伸出到合适距离
			{
					return;
			}
			
			if(Bus_Servo_Read_Angle(0)==1232)																			//舵机已经到达指定角度，表示已经夹到了
				{
					
					now_pack->state=TASK_GRAB_OR_PUSH;
					
				}
				else
					return;
		}
		else if(now_pack->state==TASK_GRAB_OR_PUSH)															//收缩
		{
			if(Bus_Servo_Read_Angle(0)!=1232)																			//没有收缩完成
			{
					return;
			}
			
			if(Bus_Servo_Read_Angle(0)==1232)																			//已经缩了
				{
					
					now_pack->state=TASK_MOVE_TO_END;
					
				}
				else
					return;
		}
		else if(now_pack->state==TASK_MOVE_TO_END)															//移动到终点
		{
			
			if(/*int motor_set_point(UART_HandleTypeDef * huart,uint8_t dir,uint8_t speed,uint16_t vel,uint8_t acc,uint8_t abs,uint8_t addr)==0*/now_pack->active==0)		//未发送成功																						//任务未执行，只发送一次防止持续发送
			{
																																						//这里是机械夹移动到终点
				return;				
			}
			my_delay_task(5);																											//延时，防止信号粘滞
			if(wait_motor_arrive(huarts[3],usart3_buffer,0x01)&&wait_motor_arrive(huarts[3],usart6_buffer,0x02))
			{				
				now_pack->state=TASK_RELEASE;																				//到达终点，进入下一个状态																																						
			}
			else 
				return;
		
		}
		else if(now_pack->state==TASK_RELEASE)																	//释放垃圾
		{
			if(Bus_Servo_Read_Angle(0)!=1232)											
			{
					
			return;
			}
			
			if(Bus_Servo_Read_Angle(0)==1232)					//已经缩了
				{
					
					now_pack->state=TASK_FINISH;
					now_pack->active=0;
				}
				else return;
		}
		else if(now_pack->state==TASK_FINISH)	//结束，发送ok
		{
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
					
				now_pack->pkt->finish=1;									//这个已经分类结束
				Send_Feedback(huarts[1], FEEDBACK_FINISH);
				now_pack->active=1;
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
