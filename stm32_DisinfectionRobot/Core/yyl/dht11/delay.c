/*
 * @Author       : yyl
 * @Date         : 2026-03-09 10:29:40
 * @LastEditors  : yyl
 * @FilePath     : \eided:\desktop\DisinfectionRobot\stm32_DisinfectionRobot\Core\yyl\dht11\delay.c
 * @LastEditTime : 2026-03-09 11:17:29
 * @Descripttion :
 * code bless us
 */
/***************STM32F103C8T6**********************
 * 文件名  ：delay.c
 * 功能    ：delay 精确延时
 * 备注    ：使用系统定时器 SysTick

********************LIGEN*************************/

#include "delay.h"

//////////////////////////////////////////////////////////////////////////////////
// 本程序只供学习使用，未经作者许可，不得用于任何商业用途
// Mini STM32 开发板
// 使用 SysTick 普通计数器模式进行延时编程
// 提供 delay_us,delay_ms
// 原子原理@ALIENTEK
// 技术论坛:www.openedv.com
// 修改日期:2010/5/27
// 版本：V1.2
// 版权所有，盗版必究
// Copyright(C) 原子原理 2009-2019
// All rights reserved
//********************************************************************************
// V1.2 修改说明
// 修正中断中调用函数死循环问题
// 防止计时不准确，使用 do while 结构!
//////////////////////////////////////////////////////////////////////////////////
static u8 fac_us = 0;  // us 延时倍乘数
static u16 fac_ms = 0; // ms 延时倍乘数
// 初始化延时函数
// 注意：HAL库已经初始化SysTick，这里只记录系统时钟用于计算
// SYSCLK:系统时钟（MHz）
void Delay_init(u8 SYSCLK)
{
	// HAL库使用SysTick作为时基，不要修改其配置
	// 假设SysTick使用HCLK时钟源（HAL库默认配置）
	fac_us = SYSCLK; // 使用HCLK时钟源
	fac_ms = (u16)fac_us * 1000;
}
// 延时nms
// 使用HAL库的延时函数，避免与SysTick冲突
void Delay_ms(u16 nms)
{
	HAL_Delay(nms);
}
// 延时nus
// nus为要延时的us数.
// 使用忙等待实现微秒级延时，避免与HAL库的SysTick冲突
void Delay_us(u32 nus)
{
	u32 ticks;
	u32 told, tnow, tcnt = 0;
	u32 reload = SysTick->LOAD; // 获取重装载值
	ticks = nus * fac_us;		// 需要的节拍数
	told = SysTick->VAL;		// 刚进入时的计数器值
	while (1)
	{
		tnow = SysTick->VAL;
		if (tnow != told)
		{
			if (tnow < told)
				tcnt += told - tnow; // 这里注意SysTick是递减计数器
			else
				tcnt += reload - tnow + told;
			told = tnow;
			if (tcnt >= ticks)
				break; // 时间超过/等于要延时的时间,则退出.
		}
	}
}
