/*
 * @Author: yyl
 * @Date: 2026-02-26 22:48:41
 * @LastEditors: yyl
 * @FilePath: \helloworld\project-name\main\main.c
 * @LastEditTime: 2026-02-27 13:18:34
 * @Descripttion:
 * code bless us
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "LED.h"

void app_main(void)
{
    led_init();
    while (1)
    {
        // 获取当前GPIO电平并翻转
        int current_level = gpio_get_level(GPIO_NUM_0);  // 修改为GPIO_NUM_2
        gpio_set_level(GPIO_NUM_0, !current_level);     // 修改为GPIO_NUM_2
        printf("hello world\n");
        vTaskDelay(1000);
    }
}