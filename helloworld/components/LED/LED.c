/*
 * @Author: yyl
 * @Date: 2026-02-27 12:24:36
 * @LastEditors: yyl
 * @FilePath: \helloworld\components\LED\LED.c
 * @LastEditTime: 2026-02-27 12:36:37
 * @Descripttion:
 * code bless us
 */
#include <stdio.h>
#include "LED.h"
#include "driver/gpio.h"
void led_init(void)
{
    gpio_config_t gpio_cfg = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_INPUT_OUTPUT,
        .pin_bit_mask = 1ull << GPIO_NUM_38,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
}
