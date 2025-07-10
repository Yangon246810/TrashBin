#ifndef __VISION_H__
#define __VISION_H__
#include "main.h"
#include "task.h"
#include "stm32f4xx_it.h"
#include "servo.h"
#define MAX_COORDS 5					//最大x，y坐标组数
#define MAX_PACKETS 10				//最大数据包数


#define	ACTION_THROW 0
#define ACTION_GRAB 1
#define ACTION_PUSH 2
#define ACTION_DISORADNIZE 3//打乱

#define NONE 0
#define RECYCLABLE 1
#define OTHER 2
#define HARMFUL 3
#define KITCHEN 4

typedef struct __attribute__((packed)) {
//    uint8_t header;												//包头
    uint8_t action;												//操作
		float depth;													//深度
    float direction;														//机械夹方向
    uint8_t type;													//分类
    float width;														//面积
		uint8_t	coord_count;									// 实际解析出来的坐标组数
    float coords[5][2];  // 最多5组
//    uint8_t tail;													//包尾
	uint8_t finish;													//分类完成标志位
	
} DataPacket;

typedef enum {
    TASK_IDLE,
    TASK_START,
    TASK_MOVE_TO_START,
    TASK_ADJUST_DIRECTION,
    TASK_GRAB_OR_PUSH,
    TASK_MOVE_TO_END,
    TASK_RELEASE,
    TASK_FINISH
} TaskState_t;

typedef struct {
    TaskState_t state;
    DataPacket *pkt;
    int step;         // 当前执行到第几步，或用于子状态控制
    uint8_t active;   // 是否该任务在执行中
		uint16_t first_trig;
} TaskRunner_t;

typedef enum
{
    FEEDBACK_RUN = 0,
    FEEDBACK_FINISH = 1,
    FEEDBACK_FULL = 2,
    FEEDBACK_UNLOADED = 3,
    FEEDBACK_STOP = 4,
}FeedBack;


extern int now_read_angle;
extern TaskRunner_t task_runners[MAX_PACKETS];
extern uint8_t packet_count;
extern DataPacket packets[MAX_PACKETS];
extern int task_count;
extern TaskRunner_t *now_pack;
char int_to_str(int num);
char float_to_str(float num);
void usart_sendstring(UART_HandleTypeDef *huart,char *str);
int extract_packets(uint8_t *buffer, size_t *len, DataPacket *packets, int max_packets);
void Send_Feedback(UART_HandleTypeDef *huart, FeedBack status);
void action_throw(void);
void action_grab(void);
void action_push(void);
#endif
