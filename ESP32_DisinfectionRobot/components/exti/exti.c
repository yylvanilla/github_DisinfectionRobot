#include <stdio.h>
#include "exti.h"
#include "driver/gpio.h"

void gpio_isr_handler(void *arg)
{
    // 获取当前IO40的电平状态并翻转
    int level = gpio_get_level(GPIO_NUM_40);
    gpio_set_level(GPIO_NUM_40, !level);
}

void exti_init(void)
{
    gpio_config_t gpio_cfg = {
        .intr_type = GPIO_INTR_NEGEDGE,
        .mode = GPIO_MODE_INPUT,
        .pin_bit_mask = (1ull << GPIO_NUM_0),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en = GPIO_PULLUP_ENABLE,
    };
    gpio_config(&gpio_cfg);

    gpio_install_isr_service(ESP_INTR_FLAG_EDGE);

    gpio_isr_handler_add(GPIO_NUM_0, gpio_isr_handler, NULL);

    esp_intr_enable(GPIO_NUM_0);
}