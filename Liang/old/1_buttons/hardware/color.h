#ifndef __COLOR_H__
#define __COLOR_H__
#include "main.h"
#include "stm32f4xx_hal.h"
#define ADDR            0x53<<1
#define DEV_I2C_DEV_ID  ADDR
#define I2C_DID_WR_MASK         0xFE
#define I2C_DID_RD_MASK         0x01


#define ControlReg_Addr 0x00
#define RGBCON_Addr     0x04

#define ID_Addr         0x06

#define CDATAL_Addr     0x12
#define CDATAH_Addr     0x13

#define RDATAL_Addr     0x10
#define RDATAM_Addr     0x11
#define RDATAH_Addr     0x12

#define GDATAL_Addr     0x0D
#define GDATAM_Addr     0x0E
#define GDATAH_Addr     0x0F

#define BDATAL_Addr     0x13
#define BDATAM_Addr     0x14
#define BDATAH_Addr     0x15

#define SCL_Pin GPIO_PIN_3
#define SCL_GPIO_Port GPIOC
#define SDA_Pin GPIO_PIN_2
#define SDA_GPIO_Port GPIOC
/* USER CODE END EFP */
#define IIC_SCL1()  SCL_GPIO_Port->ODR |= (SCL_Pin)			                /* SCL = 1 */
#define IIC_SCL0()  SCL_GPIO_Port->ODR &= ~(SCL_Pin)					/* SCL = 0 */
#define IIC_SDA1()  SDA_GPIO_Port->ODR |= (SDA_Pin)					/* SDA = 1 */
#define IIC_SDA0()  SDA_GPIO_Port->ODR &= ~(SDA_Pin)					/* SDA = 0 */
#define IIC_SDA    ((SDA_GPIO_Port->IDR & SDA_Pin) != 0)	/* 读SDA口线状态 */


extern unsigned int val_red ;
extern unsigned int val_green;
extern unsigned int val_blue ;
//extern unsigned int count_red;
//extern unsigned int count_green;
//extern unsigned int count_blue;
//extern unsigned int last_color;

//enum color{RED,GREEN,BLUE};
// 引脚初始化结构体
#define SDA_IN()  do { \
    GPIO_InitTypeDef GPIO_InitStruct = {0}; \
    GPIO_InitStruct.Pin = SDA_Pin; \
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT; \
    GPIO_InitStruct.Pull = GPIO_NOPULL; \
    HAL_GPIO_DeInit(SDA_GPIO_Port, SDA_Pin); \
    HAL_GPIO_Init(SDA_GPIO_Port, &GPIO_InitStruct); \
} while(0)

#define SDA_OUT()  do { \
    GPIO_InitTypeDef GPIO_InitStruct = {0}; \
    GPIO_InitStruct.Pin = SDA_Pin; \
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD; \
    GPIO_InitStruct.Pull = GPIO_NOPULL; \
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH; \
    HAL_GPIO_DeInit(SDA_GPIO_Port, SDA_Pin); \
    HAL_GPIO_Init(SDA_GPIO_Port, &GPIO_InitStruct); \
} while(0)

void DWT_Init(void);
void ReadColor(void);
void RGB_Config(void);
void IIC_GPIO_Init(void);
#endif
