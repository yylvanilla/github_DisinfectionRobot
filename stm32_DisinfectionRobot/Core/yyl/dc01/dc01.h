#ifndef __DC01_H
#define __DC01_H

#include "main.h" // 包含HAL库定义

#define USART3_RXBUFF_SIZE 54

// 全局变量声明，供外部调用
extern unsigned int PM25_Value;

// 函数声明
void DC01_Init(void);
void Get_PM2_5(void);

#endif
