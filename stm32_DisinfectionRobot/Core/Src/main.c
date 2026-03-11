/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2026 STMicroelectronics.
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
#include "spi.h"
#include "tim.h"
#include "usart.h"
#include "gpio.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "lcd_init.h"
#include "lcd.h"
#include "dht11.h"
#include "delay.h"
#include "dc01.h"
#include <stdio.h>  // 新增：用于 sprintf 拼接字符串
#include <string.h> // 新增：用于 strlen 计算长度
// #include "pic.h"  // 图片数据太大，暂时不使用
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

/* USER CODE BEGIN PV */
u8 temp;
u8 humi;
u8 fb_dht11;
// ============ 新增变量 ============
char tx_buffer[128];           // 用于存放要发送给 ESP32 的字符串
uint8_t dht11_cnt = 0;         // 用于给 DHT11 读取降频的计数器
uint8_t rx1_temp;              // USART1 接收单字节缓存
uint8_t rx1_buf[16];           // 接收指令字符串缓存
uint8_t rx1_cnt = 0;           // 接收计数器
uint8_t cmd_ready = 0;         // 指令接收完成标志
char cmd_str[16] = "Stop    "; // 屏幕上显示的当前指令状态
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

/* USER CODE END 0 */

/**
 * @brief  The application entry point.
 * @retval int
 */
int main(void)
{

  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_SPI1_Init();
  MX_USART1_UART_Init();
  MX_USART3_UART_Init();
  MX_TIM1_Init();
  /* USER CODE BEGIN 2 */
  LCD_Init(); // LCD初始化
  LCD_Fill(0, 0, LCD_W, LCD_H, WHITE);
  DC01_Init();
  Delay_init(72);
  // 【新增】开启 USART1 接收中断 (用于接收ESP32发来的指令)
  HAL_UART_Receive_IT(&huart1, &rx1_temp, 1);
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    dht11_cnt++;
    if (dht11_cnt >= 10)
    {
      fb_dht11 = DHT11_Read_Data(&temp, &humi);
      dht11_cnt = 0;
      Get_PM2_5();
    }

    // ============ 新增：解析控制指令 ============
    if (cmd_ready == 1)
    {
      cmd_ready = 0; // 清除标志位

      // 判断接收到的指令内容，并修改要在屏幕上显示的字符串
      if (strcmp((char *)rx1_buf, "F") == 0)
        sprintf(cmd_str, "Forward ");
      else if (strcmp((char *)rx1_buf, "B") == 0)
        sprintf(cmd_str, "Backward");
      else if (strcmp((char *)rx1_buf, "L") == 0)
        sprintf(cmd_str, "Left    ");
      else if (strcmp((char *)rx1_buf, "R") == 0)
        sprintf(cmd_str, "Right   ");
      else if (strcmp((char *)rx1_buf, "S") == 0)
        sprintf(cmd_str, "Stop    ");
    }

    // ============ LCD 屏幕显示 ============
    LCD_ShowString(0, 0, "Disinfection", RED, WHITE, 16, 0);
    LCD_ShowString(0, 20, "Robot", RED, WHITE, 16, 0);
    LCD_ShowString(0, 40, "Temp:", RED, WHITE, 16, 0);
    LCD_ShowIntNum(40, 40, temp, 3, RED, WHITE, 16);
    LCD_ShowString(70, 40, "C", RED, WHITE, 16, 0);
    LCD_ShowString(0, 60, "Humi:", RED, WHITE, 16, 0);
    LCD_ShowIntNum(40, 60, humi, 3, RED, WHITE, 16);
    LCD_ShowString(70, 60, "%", RED, WHITE, 16, 0);
    LCD_ShowString(0, 80, "PM2.5:", RED, WHITE, 16, 0);
    LCD_ShowIntNum(50, 80, PM25_Value, 4, RED, WHITE, 16);
    LCD_ShowString(85, 80, "ug/m3", RED, WHITE, 16, 0);

    // 【新增】在 y=100 的位置显示目前的遥控状态
    LCD_ShowString(0, 100, "CMD:", RED, WHITE, 16, 0);
    LCD_ShowString(40, 100, (u8 *)cmd_str, BLUE, WHITE, 16, 0);

    // ============ 发送数据给 ESP32 ============
    sprintf(tx_buffer, "温度: %d ℃, 湿度: %d %%, 灰尘: %d ug/m3\r\n", temp, humi, PM25_Value);
    HAL_UART_Transmit(&huart1, (uint8_t *)tx_buffer, strlen(tx_buffer), 100);

    HAL_Delay(100);
  }
  /* USER CODE END 3 */
}

/**
 * @brief System Clock Configuration
 * @retval None
 */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Initializes the RCC Oscillators according to the specified parameters
   * in the RCC_OscInitTypeDef structure.
   */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.HSEPredivValue = RCC_HSE_PREDIV_DIV1;
  RCC_OscInitStruct.HSIState = RCC_HSI_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL9;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
   */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV2;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

/* USER CODE BEGIN 4 */

/* USER CODE END 4 */

/**
 * @brief  This function is executed in case of error occurrence.
 * @retval None
 */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
/**
 * @brief  Reports the name of the source file and the source line number
 *         where the assert_param error has occurred.
 * @param  file: pointer to the source file name
 * @param  line: assert_param error line source number
 * @retval None
 */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
