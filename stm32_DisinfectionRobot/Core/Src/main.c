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

  u8 temp;
  u8 humi;
  u8 fb_dht11;
  float t = 0;
  // ============ 新增变量 ============
  char tx_buffer[128];   // 用于存放要发送给 ESP32 的字符串
  uint8_t dht11_cnt = 0; // 用于给 DHT11 读取降频的计数器
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
    // 【优化】每循环 10 次（即 10*100ms = 1秒）才读取一次 DHT11
   
    dht11_cnt++;
    if (dht11_cnt >= 10)
    {
      fb_dht11 = DHT11_Read_Data(&temp, &humi);
      dht11_cnt = 0;
      Get_PM2_5();
    }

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
    t += 0.11;
    // LCD_ShowPicture(80, 70, 40, 40, gImage_1);

    // ============ 新增：通过串口1将数据发送给 ESP32 ============
    // 拼接成带中文的字符串，末尾必须加 \r\n，方便 ESP32 接收或者换行
    sprintf(tx_buffer, "温度: %d ℃, 湿度: %d %%, 灰尘: %d ug/m3\r\n", temp, humi, PM25_Value);

    // 调用 HAL 库串口发送函数，超时时间设为 100ms
    HAL_UART_Transmit(&huart1, (uint8_t *)tx_buffer, strlen(tx_buffer), 100);
    // ==========================================================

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
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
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
