#include "main.h"
#include "laser.h"
#include "atk_ms53l0m.h"
#include "vl53l0x_i2c_platform.h"
#include "usart.h"
#include "delay.h"
#include <stdio.h>
#include <string.h>
#include "task.h"
//SCL---PB13
//SDA---PB10
//改引脚到atk_ms53l0_iic.h


#define DEMO_DEV_IIC_ADDDR          (ATK_MS53L0M_IIC_ADDR)                          /* IIC通讯地址 */
#define DEMO_DEVICE_MODE            VL53L0X_DEVICEMODE_SINGLE_RANGING               /* 单次测量模式 */
#define DEMO_CHECK_SIGMA_LIMIT      VL53L0X_CHECKENABLE_SIGMA_FINAL_RANGE           /* 使能SIGMA范围检查 */
#define DEMO_CHECK_SIGNAL_LIMIT     VL53L0X_CHECKENABLE_SIGNAL_RATE_FINAL_RANGE     /* 使能信号速率范围检查 */
#define DEMO_DEV_PERIODI            VL53L0X_VCSEL_PERIOD_PRE_RANGE                  /* 标识预范围容器周期 */
#define DEMO_DEV_PERIODII           VL53L0X_VCSEL_PERIOD_FINAL_RANGE                /* 标识最终范围容器周期 */

VL53L0X_Error Status = VL53L0X_ERROR_NONE;          /* 工作状态 */
VL53L0X_RangingMeasurementData_t vl53l0x_data;
char buffer[10]; // 用于存储转换后的字符串

/* VL53L0X各精度模式参数 */
/* 0：默认;1:高精度;2:长距离;3:高速 */
mode_data demo_data[ALL_VL53L0_MODE] =
{
    { (FixPoint1616_t)(0.25 * 65536),(FixPoint1616_t)(18 * 65536),33000,14,10  },   /* 一般模式 */
    { (FixPoint1616_t)(0.25 * 65536),(FixPoint1616_t)(18 * 65536),200000,14,10 },   /* 高精度 */
    { (FixPoint1616_t)(0.1 * 65536),(FixPoint1616_t)(60 * 65536),33000,18,14   },   /* 长距离 */
    { (FixPoint1616_t)(0.25 * 65536),(FixPoint1616_t)(32 * 65536),20000,14,10  },   /* 高速 */

};

/* VL53L0X设备结构体 */
static VL53L0X_Dev_t demo_dev = {
    .I2cDevAddr = ATK_MS53L0M_IIC_ADDR,                                             /* 上电默认IIC通讯地址 */
    .comms_type = 1,
    .comms_speed_khz = 400,
};

///**
// * @brief       显示设备地址
// * @param       无
// * @retval      无
// */
//static void demo_show_id(uint16_t id)
//{
//    char buf[23];
//    
//    sprintf(buf, "ATK-MS53L0M ID: 0x%04x", id);
//    
//    printf("%s\r\n", buf);
//    lcd_show_string(10, 96, 176, 16, 16, buf, BLUE);
//}
uint16_t module_id = 0;
/**
 * @brief       检测设备
 * @param       dev     : 设备
 *              iic_addr: 设备IIC通讯地址
 * @retval      0: 设备无误
 *              1: 设备有误
 */
static void demo_detect_device(VL53L0X_DEV dev, uint8_t iic_addr)
{
    
    
    /* 获取设备模块ID */
    VL53L0X_RdWord(dev, VL53L0X_REG_IDENTIFICATION_MODEL_ID, &module_id);
		//HAL_UART_Transmit(&huart1, (uint8_t *)module_id,sizeof(module_id), HAL_MAX_DELAY);
    if (module_id != ATK_MS53L0M_MODULE_ID)
    {
//        HAL_UART_Transmit(&huart1, (uint8_t *)"get id failed\n",sizeof("get id failed\n"), HAL_MAX_DELAY);
        while (1)
        {
            
            delay_ms(200);
        }
    }
    
    /* 设置设备IIC通讯地址 */
    if (iic_addr != dev->I2cDevAddr)
    {
        VL53L0X_SetDeviceAddress(dev, iic_addr << 1);
        dev->I2cDevAddr = iic_addr;
    }
    
    /* 设备一次性初始化 */
    VL53L0X_DataInit(dev);
    
}

/**
 * @brief       配置设备
 * @param       dev: 设备
 * @retval      0: 配置成功
 *              1: 配置失败
 */
static uint8_t demo_config_device(VL53L0X_DEV dev, uint8_t wmode)
{
    VL53L0X_Error status = VL53L0X_ERROR_NONE;
    uint8_t vhvsettings;
    uint8_t phasecal;
    uint32_t refspadcount;
    uint8_t isaperturespads;
    
    /* 设备基础初始化 */
    status = VL53L0X_StaticInit(dev);
    
    /* 参考校准 */
    status = VL53L0X_PerformRefCalibration(dev, &vhvsettings, &phasecal);
    
    /* 参考Spad管理 */
    status = VL53L0X_PerformRefSpadManagement(dev, &refspadcount, &isaperturespads);
    
    /* 设置设备模式 */
    status = VL53L0X_SetDeviceMode(dev, DEMO_DEVICE_MODE);
    
    /* 设置SIGMA检查范围 */
    status = VL53L0X_SetLimitCheckEnable(dev, DEMO_CHECK_SIGMA_LIMIT, 1);
    
    /* 设置信号速率检查范围 */
    status = VL53L0X_SetLimitCheckEnable(dev, DEMO_CHECK_SIGNAL_LIMIT, 1);
    
    /* 设定SIGMA范围 */
    status=VL53L0X_SetLimitCheckValue(dev, DEMO_CHECK_SIGMA_LIMIT, demo_data[wmode].sigmaLimit);
    
    /* 设定信号速率范围 */
    status=VL53L0X_SetLimitCheckValue(dev, DEMO_CHECK_SIGNAL_LIMIT, demo_data[wmode].signalLimit);
    
    /* 设定完整测距最长时间 */
    status=VL53L0X_SetMeasurementTimingBudgetMicroSeconds(dev, demo_data[wmode].timingBudget);
    
    /* 设定VCSEL脉冲周期 */
    status=VL53L0X_SetVcselPulsePeriod(dev, DEMO_DEV_PERIODI, demo_data[wmode].preRangeVcselPeriod);
    
    /* 设定VCSEL脉冲周期范围 */
    status = VL53L0X_SetVcselPulsePeriod(dev, DEMO_DEV_PERIODII, demo_data[wmode].finalRangeVcselPeriod);
    
    return status;
}



/**
 * @brief       例程演示入口函数
 * @param       无
 * @retval      无
 */
float Ldistance[5]={200,200,200,200,200};
void laser_run(void)
{
  
    //printf("ATK-MS53L0M Config Succedded!\r\n");

        Status = VL53L0X_PerformSingleRangingMeasurement(&demo_dev, &vl53l0x_data);
        
        if(Status == VL53L0X_ERROR_NONE)
        {
            laser_distence = vl53l0x_data.RangeMilliMeter;
						for(int i=0;i<4;i++)
						{
							Ldistance[i] = Ldistance[i+1];
				
						}
						Ldistance[4] = (float)laser_distence;
		

						laser_distence =0.1*Ldistance[0] + 0.1*Ldistance[1] + 0.1*Ldistance[2] + 0.25*Ldistance[3] + 0.45*Ldistance[4];
            //printf("Distance: %d mm\r\n", data);
//						HAL_UART_Transmit(&huart1, (uint8_t *)"get distence\n",sizeof("get distence\n"), HAL_MAX_DELAY);
//					  sprintf(buffer, "%d", laser_distence);
//						HAL_UART_Transmit(&huart1, (uint8_t *)buffer, strlen(buffer), HAL_MAX_DELAY);
//						HAL_UART_Transmit(&huart1, (uint8_t *)"\n",sizeof("\n"), HAL_MAX_DELAY);
        }
        
        delay_ms(300);
    
}

void laser_init()
{	
    
    atk_ms53l0m_init();                                 /* 模块初始化 */
    demo_detect_device(&demo_dev, DEMO_DEV_IIC_ADDDR);  /* 检测设备 */
    demo_config_device(&demo_dev, 2);                   /* 配置设备 */
}
