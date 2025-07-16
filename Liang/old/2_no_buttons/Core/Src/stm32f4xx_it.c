/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2024 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usart.h"
#include "sound.h"
#include "stm32f4xx_hal_tim.h"
#include "oled.h"
#include "dutsbin.h"
#include <stdbool.h>
#include "task.h"
#include "motor.h"
#include "servo.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN TD */

/* USER CODE END TD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/* External variables --------------------------------------------------------*/
extern TIM_HandleTypeDef htim4;
extern TIM_HandleTypeDef htim5;
extern TIM_HandleTypeDef htim9;
extern TIM_HandleTypeDef htim11;
extern DMA_HandleTypeDef hdma_usart1_tx;
extern DMA_HandleTypeDef hdma_usart1_rx;
extern DMA_HandleTypeDef hdma_usart2_rx;
extern DMA_HandleTypeDef hdma_usart2_tx;
extern DMA_HandleTypeDef hdma_usart6_rx;
extern DMA_HandleTypeDef hdma_usart6_tx;
extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern UART_HandleTypeDef huart6;
/* USER CODE BEGIN EV */
const uint8_t expected_response[] = {0x01, 0xFD, 0x02, 0x6B};
/* USER CODE END EV */

/******************************************************************************/
/*           Cortex-M4 Processor Interruption and Exception Handlers          */
/******************************************************************************/
/**
  * @brief This function handles Non maskable interrupt.
  */
void NMI_Handler(void)
{
  /* USER CODE BEGIN NonMaskableInt_IRQn 0 */

  /* USER CODE END NonMaskableInt_IRQn 0 */
  /* USER CODE BEGIN NonMaskableInt_IRQn 1 */
   while (1)
  {
  }
  /* USER CODE END NonMaskableInt_IRQn 1 */
}

/**
  * @brief This function handles Hard fault interrupt.
  */
void HardFault_Handler(void)
{
  /* USER CODE BEGIN HardFault_IRQn 0 */

  /* USER CODE END HardFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_HardFault_IRQn 0 */
		HAL_UART_Transmit(&huart2, (uint8_t *)"HardFault_Handler\n", sizeof("HardFault_Handler\n"), HAL_MAX_DELAY);
    /* USER CODE END W1_HardFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Memory management fault.
  */
void MemManage_Handler(void)
{
  /* USER CODE BEGIN MemoryManagement_IRQn 0 */

  /* USER CODE END MemoryManagement_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_MemoryManagement_IRQn 0 */
		HAL_UART_Transmit(&huart2, (uint8_t *)"MemManage_Handler\n", sizeof("MemManage_Handler\n"), HAL_MAX_DELAY);
    /* USER CODE END W1_MemoryManagement_IRQn 0 */
  }
}

/**
  * @brief This function handles Pre-fetch fault, memory access fault.
  */
void BusFault_Handler(void)
{
  /* USER CODE BEGIN BusFault_IRQn 0 */

  /* USER CODE END BusFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_BusFault_IRQn 0 */
		HAL_UART_Transmit(&huart2, (uint8_t *)"BusFault_Handler\n", sizeof("BusFault_Handler\n"), HAL_MAX_DELAY);
    /* USER CODE END W1_BusFault_IRQn 0 */
  }
}

/**
  * @brief This function handles Undefined instruction or illegal state.
  */
void UsageFault_Handler(void)
{
  /* USER CODE BEGIN UsageFault_IRQn 0 */

  /* USER CODE END UsageFault_IRQn 0 */
  while (1)
  {
    /* USER CODE BEGIN W1_UsageFault_IRQn 0 */
    /* USER CODE END W1_UsageFault_IRQn 0 */
  }
}

/**
  * @brief This function handles System service call via SWI instruction.
  */
void SVC_Handler(void)
{
  /* USER CODE BEGIN SVCall_IRQn 0 */

  /* USER CODE END SVCall_IRQn 0 */
  /* USER CODE BEGIN SVCall_IRQn 1 */

  /* USER CODE END SVCall_IRQn 1 */
}

/**
  * @brief This function handles Debug monitor.
  */
void DebugMon_Handler(void)
{
  /* USER CODE BEGIN DebugMonitor_IRQn 0 */

  /* USER CODE END DebugMonitor_IRQn 0 */
  /* USER CODE BEGIN DebugMonitor_IRQn 1 */

  /* USER CODE END DebugMonitor_IRQn 1 */
}

/**
  * @brief This function handles Pendable request for system service.
  */
void PendSV_Handler(void)
{
  /* USER CODE BEGIN PendSV_IRQn 0 */

  /* USER CODE END PendSV_IRQn 0 */
  /* USER CODE BEGIN PendSV_IRQn 1 */

  /* USER CODE END PendSV_IRQn 1 */
}

/**
  * @brief This function handles System tick timer.
  */
void SysTick_Handler(void)
{
  /* USER CODE BEGIN SysTick_IRQn 0 */

  /* USER CODE END SysTick_IRQn 0 */
  HAL_IncTick();
  /* USER CODE BEGIN SysTick_IRQn 1 */

  /* USER CODE END SysTick_IRQn 1 */
}

/******************************************************************************/
/* STM32F4xx Peripheral Interrupt Handlers                                    */
/* Add here the Interrupt Handlers for the used peripherals.                  */
/* For the available peripheral interrupt handler names,                      */
/* please refer to the startup file (startup_stm32f4xx.s).                    */
/******************************************************************************/

/**
  * @brief This function handles DMA1 stream5 global interrupt.
  */
void DMA1_Stream5_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream5_IRQn 0 */

  /* USER CODE END DMA1_Stream5_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart2_rx);
  /* USER CODE BEGIN DMA1_Stream5_IRQn 1 */

  /* USER CODE END DMA1_Stream5_IRQn 1 */
}

/**
  * @brief This function handles DMA1 stream6 global interrupt.
  */
void DMA1_Stream6_IRQHandler(void)
{
  /* USER CODE BEGIN DMA1_Stream6_IRQn 0 */

  /* USER CODE END DMA1_Stream6_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart2_tx);
  /* USER CODE BEGIN DMA1_Stream6_IRQn 1 */

  /* USER CODE END DMA1_Stream6_IRQn 1 */
}

/**
  * @brief This function handles TIM1 break interrupt and TIM9 global interrupt.
  */
void TIM1_BRK_TIM9_IRQHandler(void)
{
  /* USER CODE BEGIN TIM1_BRK_TIM9_IRQn 0 */

  /* USER CODE END TIM1_BRK_TIM9_IRQn 0 */
  HAL_TIM_IRQHandler(&htim9);
  /* USER CODE BEGIN TIM1_BRK_TIM9_IRQn 1 */

  /* USER CODE END TIM1_BRK_TIM9_IRQn 1 */
}

/**
  * @brief This function handles TIM1 trigger and commutation interrupts and TIM11 global interrupt.
  */
void TIM1_TRG_COM_TIM11_IRQHandler(void)
{
  /* USER CODE BEGIN TIM1_TRG_COM_TIM11_IRQn 0 */

  /* USER CODE END TIM1_TRG_COM_TIM11_IRQn 0 */
  HAL_TIM_IRQHandler(&htim11);
  /* USER CODE BEGIN TIM1_TRG_COM_TIM11_IRQn 1 */

  /* USER CODE END TIM1_TRG_COM_TIM11_IRQn 1 */
}

/**
  * @brief This function handles TIM4 global interrupt.
  */
void TIM4_IRQHandler(void)
{
  /* USER CODE BEGIN TIM4_IRQn 0 */

  /* USER CODE END TIM4_IRQn 0 */
  HAL_TIM_IRQHandler(&htim4);
  /* USER CODE BEGIN TIM4_IRQn 1 */

  /* USER CODE END TIM4_IRQn 1 */
}

/**
  * @brief This function handles USART1 global interrupt.
  */
void USART1_IRQHandler(void)
{
  /* USER CODE BEGIN USART1_IRQn 0 */
	
 if (__HAL_UART_GET_FLAG(&huart1,UART_FLAG_IDLE)!=RESET)																	//这里的总体逻辑：有垃圾信息发过来，就将垃圾信息入队，警告模式直接判定
    {
				int num=100;
			 __HAL_UART_CLEAR_IDLEFLAG(&huart1);//清除中断标志位
			 HAL_UART_DMAStop(&huart1);//停止DMA
			  len1=20-__HAL_DMA_GET_COUNTER(huart1.hdmarx);//求数据长度
				if(len1==1)		
				{
					
					switch(usart1_buffer[0])//回传
					{
						case 'H':enqueue(&head, rubbishnum,'1');rubbishnum++;break;										//有害垃圾   入队
						case 'K':enqueue(&head, rubbishnum,'2');rubbishnum++;break;										//厨余垃圾
						case 'O':enqueue(&head, rubbishnum,'3');rubbishnum++;break;										//其他垃圾
						case 'R':enqueue(&head, rubbishnum,'4');rubbishnum++;break;										//可回收垃圾
						case 'w':now_mode=2;
										 det_state=0;
										 det_cnt=0;	
										 motor_stop1();
											if(reverse_flag==0)reverse_flag=1;						
										 break;																		//警告									 
						case 'e':dequeue(&head,rubbishnum);rubbishnum--;break;																//错误,存放的上一个垃圾编号应该出队并清零
						case 'q':if(now_mode!=2)
										{now_mode=1;}
										det_state=0;
										 det_cnt=0;
										 motor_stop1();
                     if(reverse_flag==0)reverse_flag=1;
										 break;																				//正常									 
						case 'f':now_mode=0;
										 det_state=0;
										 det_cnt=0;
										 close_the_door();
										 break;																	//模式完成									
						case 'r':HAL_UART_Transmit(&huart2, (uint8_t *)"r\n",2, HAL_MAX_DELAY);	
										 clear_rubbish_queue(&head);
										 rubbishnum=0;
//										 motor_setangle(0);
										 buttom_motor_set_angle(4);
										 now_mode=0;
										 head->detect=0;
										 now=Recyclable;
										 break;																			//等待开机信号									 			
						default:num=get_num(usart1_buffer[0]);							//接收到数字的字符，出队相应的垃圾
										if(num<11)
										dequeue(&head,num);
										break;
					 }
				 }
				else if(len1==2)																			//两位数的字符
				{
					num=get_num(usart1_buffer[0])*10+get_num(usart1_buffer[1]);
					if(num<99)
					dequeue(&head,num);
				}
			
			 HAL_UART_Transmit_DMA(&huart1,usart1_buffer,len1);//回传
			 HAL_UART_Transmit_DMA(&huart2,usart1_buffer,len1);
			 usart1_buffer[0]='0';
			 usart1_buffer[1]='0';
       HAL_UART_Receive_DMA(&huart1,usart1_buffer,20); //重新开启，继续接收
    }
  /* USER CODE END USART1_IRQn 0 */
  HAL_UART_IRQHandler(&huart1);
  /* USER CODE BEGIN USART1_IRQn 1 */
  /* USER CODE END USART1_IRQn 1 */
}

/**
  * @brief This function handles USART2 global interrupt.
  */
void USART2_IRQHandler(void)
{
  /* USER CODE BEGIN USART2_IRQn 0 */
if (__HAL_UART_GET_FLAG(&huart2,UART_FLAG_IDLE)!=RESET)																	//这里的总体逻辑：有垃圾信息发过来，就将垃圾信息入队，警告模式直接判定
    {
				int num=100;
			 __HAL_UART_CLEAR_IDLEFLAG(&huart2);//清除中断标志位
			 HAL_UART_DMAStop(&huart2);//停止DMA
			  len2=20-__HAL_DMA_GET_COUNTER(huart2.hdmarx);//求数据长度
//				if(len2==1)		
//				{
//					switch(usart2_buffer[0])//回传
//					{
//							case 'H':enqueue(&head, rubbishnum,'1');rubbishnum++;break;										//有害垃圾   入队
//							case 'K':enqueue(&head, rubbishnum,'2');rubbishnum++;break;										//厨余垃圾
//							case 'O':enqueue(&head, rubbishnum,'3');rubbishnum++;break;										//其他垃圾
//							case 'R':enqueue(&head, rubbishnum,'4');rubbishnum++;break;										//可回收垃圾
//							case 'w':now_mode=2;									 
//											 break;																		//警告									 
//							case 'e':dequeue(&head,rubbishnum);rubbishnum--;break;																//错误,存放的上一个垃圾编号应该出队并清零
//							case 'q':if(now_mode!=2)
//											{ now_mode=1;}
//											 break;																				//正常									 
//							case 'f':now_mode=0;
//											 break;																	//模式完成									
//							case 'r':HAL_UART_Transmit(&huart2, (uint8_t *)"r\n",2, HAL_MAX_DELAY);										
//											 now_mode=0;
//											 break;																			//等待开机信号									 			
//							default:num=get_num(usart2_buffer[0]);							//接收到数字的字符，出队相应的垃圾
//											if(num<11)
//											dequeue(&head,num);
//											break;
//						 }
//					 }
//					else if(len2==2)																			//两位数的字符
//					{
//						num=get_num(usart2_buffer[0])*10+get_num(usart2_buffer[1]);
//						if(num<99)
//						dequeue(&head,num);
//					}
						if(usart2_buffer[0]=='n')
						{
							switch(now)
							{
								case Recyclable:HAL_UART_Transmit(&huart2, (uint8_t *)"Recyclable",sizeof("Recyclable"), HAL_MAX_DELAY);break;
								case Other:HAL_UART_Transmit(&huart2, (uint8_t *)"Other",sizeof("Other"), HAL_MAX_DELAY);break;
								case Food:HAL_UART_Transmit(&huart2, (uint8_t *)"Food",sizeof("Food"), HAL_MAX_DELAY);break;
								case Hazardous:HAL_UART_Transmit(&huart2, (uint8_t *)"Hazardous",sizeof("Hazardous"), HAL_MAX_DELAY);break;
								default:break;
							}
						}

			if(now_mode==4)
			{now_mode=0;}
			 HAL_UART_Transmit(&huart2, (uint8_t*)&now_mode,1, HAL_MAX_DELAY);
//			 HAL_UART_Transmit_DMA(&huart2,usart2_buffer,len2);//发送收到的数据
			 usart2_buffer[0]='0';
			 usart2_buffer[1]='0';
       HAL_UART_Receive_DMA(&huart2,usart2_buffer,20); //重新开启，继续接收
    }
  /* USER CODE END USART2_IRQn 0 */
  HAL_UART_IRQHandler(&huart2);
  /* USER CODE BEGIN USART2_IRQn 1 */

  /* USER CODE END USART2_IRQn 1 */
}

/**
  * @brief This function handles TIM5 global interrupt.
  */
void TIM5_IRQHandler(void)
{
  /* USER CODE BEGIN TIM5_IRQn 0 */
  /* USER CODE END TIM5_IRQn 0 */
  HAL_TIM_IRQHandler(&htim5);
  /* USER CODE BEGIN TIM5_IRQn 1 */

  /* USER CODE END TIM5_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream1 global interrupt.
  */
void DMA2_Stream1_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream1_IRQn 0 */

  /* USER CODE END DMA2_Stream1_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart6_rx);
  /* USER CODE BEGIN DMA2_Stream1_IRQn 1 */

  /* USER CODE END DMA2_Stream1_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream2 global interrupt.
  */
void DMA2_Stream2_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream2_IRQn 0 */

  /* USER CODE END DMA2_Stream2_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_rx);
  /* USER CODE BEGIN DMA2_Stream2_IRQn 1 */

  /* USER CODE END DMA2_Stream2_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream6 global interrupt.
  */
void DMA2_Stream6_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream6_IRQn 0 */

  /* USER CODE END DMA2_Stream6_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart6_tx);
  /* USER CODE BEGIN DMA2_Stream6_IRQn 1 */

  /* USER CODE END DMA2_Stream6_IRQn 1 */
}

/**
  * @brief This function handles DMA2 stream7 global interrupt.
  */
void DMA2_Stream7_IRQHandler(void)
{
  /* USER CODE BEGIN DMA2_Stream7_IRQn 0 */

  /* USER CODE END DMA2_Stream7_IRQn 0 */
  HAL_DMA_IRQHandler(&hdma_usart1_tx);
  /* USER CODE BEGIN DMA2_Stream7_IRQn 1 */

  /* USER CODE END DMA2_Stream7_IRQn 1 */
}

/**
  * @brief This function handles USART6 global interrupt.
  */
void USART6_IRQHandler(void)
{
  /* USER CODE BEGIN USART6_IRQn 0 */
if (__HAL_UART_GET_FLAG(&huart6,UART_FLAG_IDLE)!=RESET)
    {
			 __HAL_UART_CLEAR_IDLEFLAG(&huart6);//清除中断标志位
			 HAL_UART_DMAStop(&huart6);//停止DMA
			  len6=20-__HAL_DMA_GET_COUNTER(huart6.hdmarx);//求数据长度
				
				if (usart6_buffer[0] == 0x01 && usart6_buffer[1] == 0x3A)
				{
				
						if (usart6_buffer[2] & 0x02)
						{
							
							motor_wait_state=1;    
						}
			   }
			
//			 HAL_UART_Transmit_DMA(&huart6,usart6_buffer,len6);//发送收到的数据
       HAL_UART_Receive_DMA(&huart6,usart6_buffer,20); //重新开启，继续接收
    }
  /* USER CODE END USART6_IRQn 0 */
  HAL_UART_IRQHandler(&huart6);
  /* USER CODE BEGIN USART6_IRQn 1 */

  /* USER CODE END USART6_IRQn 1 */
}

/* USER CODE BEGIN 1 */

/* USER CODE END 1 */
