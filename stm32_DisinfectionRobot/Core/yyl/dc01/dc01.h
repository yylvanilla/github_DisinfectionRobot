#ifndef __USART3_H
#define __USART3_H

#include "stm32f10x.h" // Device header
#include "oled.h"
#include "usart.h"

/*****************辰哥单片机设计******************
                                            STM32
 * 项目			:	D01粉尘传感器实验
 * 版本			:   V1.0
 * 日期			:   2025.7.28
 * MCU			:	STM32F103C8T6
 * 接口			:	参串口3
 * BILIBILI  	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥
**********************BEGIN***********************/

#define USART3_RXBUFF_SIZE 54

void USART3_Config(void);
uint8_t Usart3_GetRxFlag(void);
void Get_PM2_5(void);
extern int PM25_Value;

#endif

#endif
