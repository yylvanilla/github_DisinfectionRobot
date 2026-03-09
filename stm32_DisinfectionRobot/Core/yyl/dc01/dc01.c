/*
 * @Author       : yyl
 * @Date         : 2026-03-09 16:58:09
 * @LastEditors  : yyl
 * @FilePath     : \eided:\desktop\DisinfectionRobot\stm32_DisinfectionRobot\Core\yyl\dc01\dc01.c
 * @LastEditTime : 2026-03-09 17:40:45
 * @Descripttion :
 * code bless us
 */
#include "usart3.h"
#include <stdbool.h>

/*****************辰哥单片机设计******************
											STM32
 * 项目			:	D01粉尘传感器实验
 * 版本			:   V1.0
 * 日期			:   2025.7.28
 * MCU			:	STM32F103C8T6
 * 接口			:	串口3
 * BILIBILI	    :	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥
**********************BEGIN***********************/

unsigned char Usart3RecBuf[USART3_RXBUFF_SIZE]; // 串口2接收数据缓存
unsigned int Rx3Counter = 0;					// 串口2收到数据标志位
bool rev_start = 0;								// 接收开始标志
bool rev_stop = 0;								// 接收停止标志
u8 pmBuf[5];									// pm2.5数据缓存数组
#define RATIO 1.0								// 校准系数，选择范围0.1~1.0 （传感器一般不需要校准，选择1.0即可）

void USART3_Config(void)
{
	// GPIO端口设置
	GPIO_InitTypeDef GPIO_InitStructure;
	USART_InitTypeDef USART_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;

	RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3, ENABLE); // 使能USART3，GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);  // 使能GPIOB时钟

	// USART3_TX   GPIOB.10
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_10; // PB10
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP; // 复用推挽输出
	GPIO_Init(GPIOB, &GPIO_InitStructure);			// 初始化GPIOB.10

	// USART3_RX	  GPIOB.11初始化
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;			  // PB11
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING; // 浮空输入
	GPIO_Init(GPIOB, &GPIO_InitStructure);				  // 初始化GPIOB.11

	// Usart3 NVIC 配置
	NVIC_InitStructure.NVIC_IRQChannel = USART3_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0; // 抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 4;		  // 子优先级4
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;			  // IRQ通道使能
	NVIC_Init(&NVIC_InitStructure);							  // 根据指定的参数初始化VIC寄存器

	// USART 初始化设置

	USART_InitStructure.USART_BaudRate = 9600;										// 串口波特率
	USART_InitStructure.USART_WordLength = USART_WordLength_8b;						// 字长为8位数据格式
	USART_InitStructure.USART_StopBits = USART_StopBits_1;							// 一个停止位
	USART_InitStructure.USART_Parity = USART_Parity_No;								// 无奇偶校验位
	USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件数据流控制
	USART_InitStructure.USART_Mode = USART_Mode_Rx | USART_Mode_Tx;					// 收发模式

	USART_Init(USART3, &USART_InitStructure);	   // 初始化串口3
	USART_ITConfig(USART3, USART_IT_RXNE, ENABLE); // 开启串口接受中断
	USART_Cmd(USART3, ENABLE);					   // 使能串口3
}

void USART3_IRQHandler(void) // 串口3中断服务程序
{
	uint8_t Res;

	if (USART_GetITStatus(USART3, USART_IT_RXNE) != RESET) // 接收中断(接收到的数据必须是0x0d 0x0a结尾)
	{
		Res = USART_ReceiveData(USART3);	  // 接收模块的数据
		if ((Res == 0XA5) && (rev_stop == 0)) // 如果收到0xA5，便开始接收
		{
			rev_start = 1;
		}
		if (rev_start == 1) // 标志位为1，开始接收
		{
			Usart3RecBuf[Rx3Counter] = Res; // 字符存到数组中
			Rx3Counter++;
			if (Rx3Counter >= 4) // 一帧数据接收完成
			{
				rev_start = 0;
				rev_stop = 1;
				Rx3Counter = 0;
			}
		}
	}

	if (USART_GetFlagStatus(USART3, USART_FLAG_ORE) == SET)
	{
		USART_ClearFlag(USART3, USART_FLAG_ORE);
	}
	USART_ClearITPendingBit(USART3, USART_IT_RXNE);
}

void Get_PM2_5(void) // 获取PM2.5值
{
	char i = 0;

	Rx3Counter = 0;
	if (rev_stop == 1) // 串口数据接收完成
	{
		for (i = 0; i < 4; i++)
		{
			pmBuf[i] = Usart3RecBuf[i];
		}
		/* 校验数据是否接收正确，校验方法：判断前面3个字节累加和取低7位是否和最后第4个字节相等 */
		if (((pmBuf[0] + pmBuf[1] + pmBuf[2]) & 0x7F) == pmBuf[3])
		{
			PM25_Value = (unsigned int)((pmBuf[1] * 128) + pmBuf[2]) * RATIO; // 计算PM2.5(ug/m3) = (pmBuf[1]*128) + pmBuf[2] ；
		}
		rev_stop = 0;
	}
}
