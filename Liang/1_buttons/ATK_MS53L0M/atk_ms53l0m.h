/**
 ****************************************************************************************************
 * @file        atk_ms53l0m.h
 * @author      正点原子团队(ALIENTEK)
 * @version     V1.0
 * @date        2024-06-12
 * @brief       ATK-MS53L0M模块驱动代码
 * @license     Copyright (c) 2020-2032, 广州市星翼电子科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:正点原子 STM32F407开发板
 * 在线视频:www.yuanzige.com
 * 技术论坛:www.openedv.com
 * 公司网址:www.alientek.com
 * 购买地址:openedv.taobao.com
 *
 ****************************************************************************************************
 */

#ifndef __ATK_MS53L0M_H
#define __ATK_MS53L0M_H

#include "mysys.h"
#include "atk_ms53l0m_iic.h"
#include "vl53l0x_api.h"

/* ATK-MS53L0M模块上电默认IIC通讯地址 */
#define ATK_MS53L0M_IIC_ADDR    0x52

/* ATK-MS53L0模块ID */
#define ATK_MS53L0M_MODULE_ID   0xEEAA

enum
{
    VL53L0_GENERAL_MODE = 0,            /* 一般模式 */
    VL53L0_HIPRECI_MODE = 1,            /* 高精度 */
    VL53L0_LONG_MODE = 2,               /* 长距离 */
    VL53L0_HISPEED_MODE = 3,            /* 高速模式 */
    ALL_VL53L0_MODE
};

enum 
{
    TOF_ERROR  = 0x00,                  /* 传感器错误 */   
    TOF_STANDY = 0x01,                  /* 预备工作 */  
    TOF_STOP   = 0x02,                  /* 暂停工作 */
    TOF_START  = 0x03,                  /* 开始工作 */
};

/* vl53l0x模式配置参数集 */
typedef struct
{
    FixPoint1616_t signalLimit;         /* Signal极限数值 */
    FixPoint1616_t sigmaLimit;          /* Sigmal极限数值 */
    uint32_t timingBudget;              /* 采样时间周期 */
    uint8_t preRangeVcselPeriod ;       /* VCSEL脉冲周期 */
    uint8_t finalRangeVcselPeriod ;     /* VCSEL脉冲周期范围 */

} mode_data;

/* 操作函数 */
void atk_ms53l0m_init(void);

#endif
