/*
 * @Author       : yyl
 * @Date         : 2026-02-27 22:45:58
 * @LastEditors  : yyl
 * @FilePath     : \test1\components\timer\timer.c
 * @LastEditTime : 2026-02-28 11:04:46
 * @Descripttion :
 * code bless us
 */
#include <stdio.h>
#include "timer.h"
#include "driver/gpio.h"
#include "driver/gptimer.h"
#include "esp_attr.h"

gptimer_handle_t mytimer;
int flag_500ms = 0;

bool IRAM_ATTR mytimer_alarm_cb(gptimer_handle_t timer, const gptimer_alarm_event_data_t *edata, void *user_ctx)
{
    flag_500ms = 1;
    return 0;
}

void gptimer_init(void)
{
    gptimer_config_t mytimer_config = {

        .clk_src = GPTIMER_CLK_SRC_DEFAULT,
        .direction = GPTIMER_COUNT_UP,
        .flags.intr_shared = 0,
        .intr_priority = 0,
        .resolution_hz = 1000000, // 1us
    };
    gptimer_new_timer(&mytimer_config, &mytimer);

    gptimer_alarm_config_t mytimer_alarm_config = {
        .alarm_count = 500000, // 500ms
        .flags.auto_reload_on_alarm = true,
        .reload_count = 0,
    };
    gptimer_set_alarm_action(mytimer, &mytimer_alarm_config);

    gptimer_event_callbacks_t mytimer_cbs = {
        .on_alarm = mytimer_alarm_cb,
    };
    gptimer_register_event_callbacks(mytimer, &mytimer_cbs, NULL);

    gptimer_enable(mytimer);

    gptimer_start(mytimer);
}