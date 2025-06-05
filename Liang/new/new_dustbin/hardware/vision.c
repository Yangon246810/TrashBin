#include "vision.h"
#include "motor.h"
#include "string.h"
#include "usart.h"
DataPacket packets[MAX_PACKETS];
TaskRunner_t task_runners[MAX_PACKETS];//真正要用的是这个
uint8_t packet_count = 0;
TaskRunner_t *now_pack;
int task_count = 0;
// ----------------- 解析单个数据包 -------------------
int parse_data_packet(uint8_t *buf, size_t len, DataPacket *pkt)
{
    if (len < (1 + 4 + 1 + 4 + 1)) return -1; // 最小包体长度校验
    
    size_t pos = 0;
    pkt->action = buf[pos++];
    
    // 取float direction
    memcpy((void*)&pkt->direction, &buf[pos], sizeof(float));
    pos += sizeof(float);
    
    pkt->type = buf[pos++];
    
    memcpy((void*)&pkt->width, &buf[pos], sizeof(float));
    pos += sizeof(float);
        
    for (uint8_t i = 0; i < 2; i++)
    {
        memcpy((void*)&pkt->coords[i][0], &buf[pos], sizeof(float));
        pos += sizeof(float);
        memcpy((void*)&pkt->coords[i][1], &buf[pos], sizeof(float));
        pos += sizeof(float);
    }
    return 0; // 成功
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


//FE 01 00 00 20 41 02 CD CC 4C 3F 02 00 00 80 3F 00 00 00 40 00 00 40 40 00 00 80 40 FF                                 

//回传函数
void Send_Feedback(UART_HandleTypeDef *huart, FeedBack status)
{
    uint8_t packet[3];
    packet[0] = 0xFE;          // 包头
    packet[1] = (uint8_t)status; // 状态码
    packet[2] = 0xFF;          // 包尾

    HAL_UART_Transmit(huart, packet, sizeof(packet), HAL_MAX_DELAY);
}

void action_throw(void)
{
		if(now_pack->state==TASK_START||now_pack->state==TASK_MOVE_TO_START)//开始执行任务
		{
			now_pack->state=TASK_MOVE_TO_START;
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
					//这里是机械夹移动到起点,可以顺便调整舵机的方向和夹爪张开程度
				
				
				now_pack->active=1;
			}
			my_delay_task(5);
			if(wait_motor_arrive(huarts[3],usart3_buffer)&&wait_motor_arrive(huarts[6],usart6_buffer))
			{
				
				now_pack->state=TASK_ADJUST_DIRECTION;
				now_pack->active=0;
			}
		
		}
		else if(now_pack->state==TASK_ADJUST_DIRECTION)//伸出，夹取
		{
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
					//这里是机械夹伸出，夹取
				
				
				now_pack->active=1;
			}
			
			if(Bus_Servo_Read_Angle(0)==1232)					//已经夹到了
				{
					
					now_pack->state=TASK_GRAB_OR_PUSH;
					now_pack->active=0;
				}
		}
		else if(now_pack->state==TASK_GRAB_OR_PUSH)//收缩
		{
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
					//这里是机械夹伸出，夹取
				
				
				now_pack->active=1;
			}
			
			if(Bus_Servo_Read_Angle(0)==1232)					//已经缩了
				{
					
					now_pack->state=TASK_MOVE_TO_END;
					now_pack->active=0;
				}
		}
		else if(now_pack->state==TASK_MOVE_TO_END)//移动到终点
		{
			
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
					//这里是机械夹移动到起点,可以顺便调整舵机的方向和夹爪张开程度
				
				
				now_pack->active=1;
			}
			my_delay_task(5);
			if(wait_motor_arrive(huarts[3],usart3_buffer)&&wait_motor_arrive(huarts[6],usart6_buffer))
			{
				
				now_pack->state=TASK_RELEASE;
				now_pack->active=0;
			}
		
		}
		else if(now_pack->state==TASK_RELEASE)//释放垃圾
		{
			if(now_pack->active==0)											//任务未执行，只发送一次防止持续发送
			{
					//这里是机械夹伸出，夹取
				
				
				now_pack->active=1;
			}
			
			if(Bus_Servo_Read_Angle(0)==1232)					//已经缩了
				{
					
					now_pack->state=TASK_FINISH;
					now_pack->active=0;
				}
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

void action_grab(void)
{
	
	
}

void action_push(void)
{
	
	
}