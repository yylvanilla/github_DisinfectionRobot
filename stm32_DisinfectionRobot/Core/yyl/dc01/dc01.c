/*
 * @Author       : yyl
 * @Date         : 2026-03-09 16:58:09
 * @LastEditors  : yyl
 * @FilePath     : \eided:\desktop\DisinfectionRobot\stm32_DisinfectionRobot\Core\yyl\dc01\dc01.c
 * @LastEditTime : 2026-03-11 19:05:15
 * @Descripttion :
 * code bless us
 */
#include "dc01.h"
#include "usart.h" // 确保包含CubeMX生成的usart.h，其中定义了huart3
#include <stdbool.h>

// 外部引用CubeMX生成的句柄
extern UART_HandleTypeDef huart3;
extern UART_HandleTypeDef huart1; // 新增：引入串口1句柄

// 新增：引入 main.c 中定义的串口1接收相关变量
extern uint8_t rx1_temp;
extern uint8_t rx1_buf[16];
extern uint8_t rx1_cnt;
extern uint8_t cmd_ready;
uint8_t Usart3RecBuf[USART3_RXBUFF_SIZE]; // 接收缓冲区
uint8_t pmBuf[5];						  // 数据处理缓冲区
uint8_t rx_temp;						  // 用于HAL库接收单个字节的临时变量
unsigned int Rx3Counter = 0; // 接收计数器
bool rev_start = 0;			 // 接收开始标志
bool rev_stop = 0;			 // 接收完成标志
unsigned int PM25_Value = 0; // PM2.5最终结果

#define RATIO 1.0 // 校准系数

/**
 * @brief  初始化传感器接收
 * @note   需要在 main.c 的 while(1) 之前调用一次
 */
void DC01_Init(void)
{
	// 开启串口接收中断，接收1个字节存入 rx_temp
	HAL_UART_Receive_IT(&huart3, &rx_temp, 1);
}

/**
 * @brief  HAL库串口接收完成回调函数
 * @param  huart: 串口句柄
 * @note   替代了标准库的 USART3_IRQHandler 中的逻辑
 */
/**
 * @brief  HAL库串口接收完成回调函数 (处理 USART1 和 USART3)
 */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
	// ================= 处理 USART3 (PM2.5传感器) =================
	if (huart->Instance == USART3)
	{
		if ((rx_temp == 0xA5) && (rev_stop == 0))
		{
			rev_start = 1;
			Rx3Counter = 0;
		}

		if (rev_start == 1)
		{
			Usart3RecBuf[Rx3Counter] = rx_temp;
			Rx3Counter++;

			if (Rx3Counter >= 4)
			{
				rev_start = 0;
				rev_stop = 1;
				Rx3Counter = 0;
			}
		}
		// 重新开启 USART3 中断
		HAL_UART_Receive_IT(&huart3, &rx_temp, 1);
	}

	// ================= 处理 USART1 (ESP32网页遥控指令) =================
	else if (huart->Instance == USART1)
	{
		if (rx1_temp == '$') // 收到帧头 '$'
		{
			rx1_cnt = 0; // 计数器清零，准备接收指令内容
		}
		else if (rx1_temp == '#') // 收到帧尾 '#'
		{
			rx1_buf[rx1_cnt] = '\0'; // 加上字符串结束符，方便使用 strcmp 比较
			cmd_ready = 1;			 // 标记一个完整指令接收完毕
		}
		else // 正常接收内容
		{
			if (rx1_cnt < 15) // 防止数组越界
			{
				rx1_buf[rx1_cnt++] = rx1_temp;
			}
		}
		// 重新开启 USART1 中断
		HAL_UART_Receive_IT(&huart1, &rx1_temp, 1);
	}
}

/**
 * @brief  解析PM2.5数据
 * @note   需要在 main.c 的 while(1) 中循环调用
 */
void Get_PM2_5(void)
{
	uint8_t i = 0;

	if (rev_stop == 1) // 串口数据接收完成标志
	{
		// 数据搬运
		for (i = 0; i < 4; i++)
		{
			pmBuf[i] = Usart3RecBuf[i];
		}

		/* 校验数据 */
		// 协议：Header(0xA5) + PM_H + PM_L + CheckSum
		// CheckSum = (Byte0 + Byte1 + Byte2) & 0x7F
		if (((pmBuf[0] + pmBuf[1] + pmBuf[2]) & 0x7F) == pmBuf[3])
		{
			// 计算 PM2.5 (ug/m3) = (High * 128) + Low
			PM25_Value = (unsigned int)((pmBuf[1] * 128) + pmBuf[2]) * RATIO;
			if (PM25_Value >= 999)
			{
				PM25_Value = 999;
				/* code */
			}
		}

		// 清除标志位，允许接收下一帧
		rev_stop = 0;
		Rx3Counter = 0; // 双重保险
	}
}