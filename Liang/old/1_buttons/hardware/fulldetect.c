#include "fulldetect.h"
#include "usart.h"
#include "dutsbin.h"
int det=1;
int detstate=3;
void mydetect(void)
{
	motor_wait_state=0;
	if(detstate==3)
	{
//		buttom_motor_set_angle(detstate);//电机往回转到垃圾桶边缘
//		HAL_UART_Transmit(&huart2, (uint8_t *)"3\n",sizeof("3\n"), HAL_MAX_DELAY);
		detstate=1;
	}
	else if(detstate==2)//转过边缘
	{
		det=1;
		buttom_motor_set_angle(2);
		now-=90;														//当前桶位
		if(now<0)
			now=270;
//		HAL_UART_Transmit(&huart2, (uint8_t *)"2\n",sizeof("2\n"), HAL_MAX_DELAY);
		detstate=1;
	}
	else if(detstate==1)//真正检测满载
	{
		det=0;
		below_threshold_count=0;
		buttom_motor_set_angle(1);
//		HAL_UART_Transmit(&huart2, (uint8_t *)"1\n",sizeof("1\n"), HAL_MAX_DELAY);
		detstate=2;
	}
	
}
