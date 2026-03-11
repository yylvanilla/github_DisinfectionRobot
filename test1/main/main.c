/*
 * @Author       : yyl
 * @Date         : 2026-02-27 13:23:25
 * @LastEditors  : yyl
 * @FilePath     : \test1\main\main.c
 * @LastEditTime : 2026-03-11 11:16:52
 * @Descripttion :
 * code bless us
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "led.h"
#include "exti.h"
#include "timer.h"
#include "myuart.h"
#include "driver/uart.h"
#include "camera.h"
#include "wifista.h"
#include "nvs_flash.h"

void gpio_toggle(gpio_num_t gpio_num)
{
    int level = gpio_get_level(gpio_num);
    gpio_set_level(gpio_num, !level);
}

void led_task(void *pvParameter)
{
    while (1)
    {
        // gpio_set_level(GPIO_NUM_40, 1);
        // vTaskDelay(500);
        // gpio_set_level(GPIO_NUM_40, 0);
        // vTaskDelay(500);
        vTaskDelay(5);
    }
}
void uart_task(void *pvParameter)
{
    while (1)
    {
        printf("UART Task Running...\n");
        vTaskDelay(1000);
    }
}

void app_main(void)
{
    led_init();
    exti_init();
    gptimer_init();
    uart_init();
    camera_init();
    nvs_flash_init();
    wifista_init();

    // uint8_t uart_receive[1024] = {0}; // 使用 {0} 初始化数组
    // int uart_len = 0;
    // xTaskCreatePinnedToCore(led_task, "LED Task", 2048, NULL, 5, NULL, 0);
    // xTaskCreatePinnedToCore(uart_task, "UART Task", 2048, NULL, 5, NULL, 0);
    while (1)
    {
        // if (flag_500ms == 1)
        // {
        //     flag_500ms = 0;
        //     gpio_toggle(GPIO_NUM_40);
        //     printf("Timer Alarm Triggered!\n");
        //     /* code */
        // }

        // uart_len = uart_read_bytes(UART_NUM_1, uart_receive, 1024, 100);
        // if (uart_len > 0)
        // {
        //     uart_write_bytes(UART_NUM_1, uart_receive, uart_len);
        //     uart_flush(UART_NUM_1);
        //     /* code */
        // }

        /* code */
        vTaskDelay(10); // 添加延时，防止看门狗超时
    }
}
