#ifndef __laser_H__
#define __laser_H__
#include "main.h"

#define MAX_LASER_DISTENCE			144										//激光模块检测到的最小正常距离，小于这个距离代表有垃圾
//extern uint8_t count;

///* IO操作 */
//#define ATK_MS53L0M_IIC_SCL(x)                   do{ x ?                                                                                             \
//                                                    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_6, GPIO_PIN_SET) :    \
//                                                    HAL_GPIO_WritePin(GPIOC,  GPIO_PIN_6, GPIO_PIN_RESET);   \
//                                                }while(0)

//#define ATK_MS53L0M_IIC_SDA(x)                   do{ x ?                                                                                             \
//                                                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_SET) :    \
//                                                    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_12, GPIO_PIN_RESET);   \
//                                                }while(0)

//#define ATK_MS53L0M_IIC_READ_SDA()               HAL_GPIO_ReadPin(GPIOA, GPIO_PIN_12)

///* 操作函数 */
//void atk_ms53l0m_iic_start(void);                /* 产生IIC起始信号 */
//void atk_ms53l0m_iic_stop(void);                 /* 产生IIC停止信号 */
//uint8_t atk_ms53l0m_iic_wait_ack(void);          /* 等待IIC应答信号 */
//void atk_ms53l0m_iic_ack(void);                  /* 产生ACK应答信号 */
//void atk_ms53l0m_iic_nack(void);                 /* 不产生ACK应答信号 */
//void atk_ms53l0m_iic_send_byte(uint8_t dat);     /* IIC发送一个字节 */
//uint8_t atk_ms53l0m_iic_read_byte(uint8_t ack);  /* IIC接收一个字节 */
//void atk_ms53l0m_iic_init(void);                 /* 初始化IIC接口 */
////void Delay_Init(void);
////void Delay_us(uint32_t us); 

void laser_run(void);
void laser_init(void);
#endif
