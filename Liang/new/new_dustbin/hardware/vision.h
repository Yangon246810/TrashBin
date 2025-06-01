#ifndef __VISION_H__
#define __VISION_H__
#include "main.h"

#define MAX_COORDS 5					//最大x，y坐标组数
#define MAX_PACKETS 10				//最大数据包数
typedef struct __attribute__((packed)) {
//    uint8_t header;												//包头
    uint8_t action;												//操作
    float direction;														//机械夹方向
    uint8_t type;													//分类
    float width;														//面积
		uint8_t	coord_count;									// 实际解析出来的坐标组数
    float coords[5][2];  // 最多5组
//    uint8_t tail;													//包尾
	uint8_t finish;													//分类完成标志位
	
} DataPacket;

extern uint8_t packet_count;
extern DataPacket packets[MAX_PACKETS];
int extract_packets(uint8_t *buffer, size_t *len, DataPacket *packets, int max_packets);
#endif
