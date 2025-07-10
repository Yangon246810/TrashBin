#include "color.h"
#include "usart.h"

unsigned int Red = 0;
unsigned int Green  = 0;
unsigned int Blue = 0;
unsigned int val_red = 0;
unsigned int val_green = 0;
unsigned int val_blue = 0;
//unsigned int count_red = 0;
//unsigned int count_green = 0;
//unsigned int count_blue = 0;
//unsigned int last_color =0;
//unsigned int now_color =0;
// 初始化 DWT 计数器（在 main 函数或 IIC 初始化中调用一次）
void DWT_Init(void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

// 微秒延时函数
void Delay_us(uint32_t us)
{	
    uint32_t cycles = (SystemCoreClock / 1000000L) * us;
    uint32_t start = DWT->CYCCNT;
    while ((DWT->CYCCNT - start) < cycles);	
}


#define Delay_10us()  Delay_us(10)
//================================================

void IIC_Start(void)
{ 

	IIC_SDA1();
	Delay_10us();			
	IIC_SCL1();
	Delay_10us();
	IIC_SDA0();
	Delay_10us();		
	IIC_SCL0();
	Delay_10us();	

}
//================================================
void IIC_Stop(void)
{
	IIC_SCL0();
	Delay_10us();
	IIC_SDA0();
	Delay_10us();
	IIC_SCL1();
	Delay_10us();
	IIC_SDA1();
	Delay_10us();	
}
//================================================
void IIC_ACK(void)
{
	IIC_SDA0();
	Delay_10us();
	
	IIC_SCL1();
	Delay_10us();
	
	IIC_SCL0();
	Delay_10us();
}
//================================================
void IIC_NoAck(void)
{
	IIC_SDA1();
	Delay_10us();
	
	IIC_SCL1();
	Delay_10us();
	
	IIC_SCL0();
	Delay_10us();
}
//================================================
uint8_t IIC_ReadByte(void)
{
	uint8_t ucValue;
	uint8_t ucIndex;
	SDA_IN() ;
	ucValue=0;
	for ( ucIndex = 0; ucIndex < 8; ucIndex++ )
	{		
	    ucValue <<= 1;
			IIC_SCL0();
			Delay_10us();
		  IIC_SCL1();
			Delay_10us();
                		
			if(IIC_SDA){
					ucValue |= 1;
			}
			Delay_10us();
			IIC_SCL0();
			Delay_10us();
	}
	SDA_OUT() ;
	return ucValue;
}

//================================================
void IIC_WriteByte( uint8_t ucData )
{
	uint8_t i;
	for( i = 0; i < 8; i++ )
	{
		IIC_SCL0();
  	Delay_10us();
		if((ucData & 0x80) == 0x80)
		{ 
			IIC_SDA1();
		}
		else
		{
			IIC_SDA0();
			Delay_10us();
		}
		Delay_10us();
		IIC_SCL1();
  	Delay_10us();
		ucData <<= 1;
		IIC_SCL0();
		Delay_10us();
	}
	SDA_IN(); 
	Delay_10us();
	IIC_SCL0();
	Delay_10us();
	IIC_SCL1();
	Delay_10us();
	IIC_SCL0();
	Delay_10us();   
  SDA_OUT();
} 

void IIC_WriteCmd(uint8_t uCmd){
		IIC_Start();
		IIC_WriteByte(DEV_I2C_DEV_ID);
		IIC_WriteByte(uCmd);
		IIC_Stop();
}


uint8_t IIC_ReadReg(uint8_t bReg){
		uint8_t Temp;
		IIC_WriteCmd(bReg);
		IIC_Start();
		IIC_WriteByte(DEV_I2C_DEV_ID|I2C_DID_RD_MASK);
		Temp=IIC_ReadByte();
		IIC_NoAck();
		IIC_Stop();
		return Temp;
}       

uint32_t IIC_Read2Reg(uint8_t bReg){
		uint32_t Temp;
		uint32_t TempData = 0;
		IIC_WriteCmd(bReg);  //要读的寄存器 bReg
		IIC_Start();
		IIC_WriteByte(DEV_I2C_DEV_ID|I2C_DID_RD_MASK);  //开始发送读指令
	
		Temp=IIC_ReadByte(); //开始读一个字节
    IIC_ACK();              //应答 读第二个字节
		TempData |= Temp;    		//存储低位
	     
                      
		Temp=IIC_ReadByte(); //读   
		TempData |=(unsigned int)(Temp << 8);      //存储高位
		IIC_NoAck();					//不回应
		IIC_Stop();
		return TempData;
} 

void IIC_WriteReg(uint8_t bReg,uint8_t bData){
	
		IIC_Start();
		IIC_WriteByte(DEV_I2C_DEV_ID);
		IIC_WriteByte(bReg);
		IIC_WriteByte(bData);
		IIC_Stop();
}

void RGB_Config(void)
{
	
  //复位寄存器，200ms积分时间，CRGB通道全部开启
	
	IIC_WriteReg(ControlReg_Addr, 0x06);
	IIC_WriteReg(0x04, 0x41);
	IIC_WriteReg(0x05, 0x01);
	
}


void ReadColor(void)                 //传感器获取颜色
{
//	last_color=now_color;
  int index = 0;
  uint32_t ColorData[6] = {0};//存储 RGB 各通道的低8位和高8位共6个字节
	uint32_t Temp;//临时保存每次读取的 16 位（两个字节）颜色数据
  //红色
  
	Temp = IIC_Read2Reg(0x10);							//##读取0x10两个字节
  ColorData[index++] = Temp & 0xff; // 红色低8位
	ColorData[index++] = (Temp >> 8) & 0xff;// 红色高8位
	Temp = IIC_Read2Reg(0x0D);//分别读取绿色
	ColorData[index++] = Temp & 0xff;
	ColorData[index++] = (Temp >> 8) & 0xff;
	Temp = IIC_Read2Reg(0x13);//蓝色
	ColorData[index++] = Temp & 0xff;
	ColorData[index++] = (Temp >> 8) & 0xff;
	//将高8位和低8位重新合并为 16 位无符号整数
  Red = ((unsigned int)(ColorData[1] & 0xff) << 8 | (ColorData[0] & 0xff)); //2.06
  Green = ((unsigned int)(ColorData[3] & 0xff) << 8 | (ColorData[2] & 0xff));
  Blue = ((unsigned int)(ColorData[5] & 0xff) << 8 | (ColorData[4] & 0xff));

  if (Red > 4500) Red = 4500;    //4500.7600.4600分别是检测到纯白色纸张时，所检测到的校准值，如果颜色识别不准确可以修改这里的校准值。
  if (Green > 7600) Green = 7600;
  if (Blue > 4600) Blue = 4600;
  val_red =   Red / 17;
  val_blue = Blue / 18;
  val_green = Green / 29;

	
	//判断哪个颜色通道最大，认为它是当前颜色
  if (val_red > val_green && val_red > val_blue)
  {
    val_red = 255;
    val_green = 0;
    val_blue = 0;
//		now_color=RED;
  }
  else if (val_green > val_red && val_green > val_blue)
  {

    val_green = 255;
    val_red = 0;
    val_blue = 0;
//		now_color=GREEN;
  }
  else if (val_blue > val_red && val_blue >  val_green)
  {
    val_blue = 255;
    val_red = 0;
    val_green = 0;
//		now_color=BLUE;
  }
//	color_counter(last_color);
}

//void color_counter(int last_color)
//{
//	if(last_color==now_color)
//	{
//		switch(now_color)
//		{
//			case RED:count_red++;break;
//			case GREEN:count_green++;break;
//			case BLUE:count_blue++;break;
//			default:break;
//		}
//	}
//	else
//	{
//		switch(now_color)
//		{
//			case RED:count_red++;count_green=0;count_blue=0;break;
//			case GREEN:count_green++;count_blue=0;count_red=0;break;
//			case BLUE:count_blue++;count_red=0;count_green=0;break;
//			default:break;
//		}
//	
//	}
//	
//}

void IIC_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // 打开GPIOB时钟（很重要）
    __HAL_RCC_GPIOC_CLK_ENABLE();

    
    GPIO_InitStruct.Pin = GPIO_PIN_3 | GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_OD;     // 开漏输出模式
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    // 初始拉高（I2C空闲状态）
    HAL_GPIO_WritePin(GPIOC, GPIO_PIN_2 | GPIO_PIN_3, GPIO_PIN_SET);
}