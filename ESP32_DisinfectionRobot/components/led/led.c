/*
 * @Author: yyl
 * @Date: 2026-02-27 13:57:17
 * @LastEditors: yyl
 * @FilePath: \test1\components\led\led.c
 * @LastEditTime: 2026-02-27 22:47:20
 * @Descripttion:
 * code bless us
 */
#include <stdio.h>
#include "led.h"
#include "driver/gpio.h"

void led_init(void)
{
    gpio_config_t gpio_cfg = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pin_bit_mask = (1ull << GPIO_NUM_40),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&gpio_cfg);
}