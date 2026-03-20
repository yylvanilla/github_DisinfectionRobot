#include <stdio.h>
#include "timer.h"
#include "driver/gpio.h"
#include "driver/uart.h"

void uart_init(void)
{
    uart_config_t uart_config = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_8_BITS,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .parity = UART_PARITY_DISABLE,
        .rx_flow_ctrl_thresh = 0,
        .source_clk = UART_SCLK_DEFAULT,
        .stop_bits = UART_STOP_BITS_1,
    };
    uart_param_config(UART_NUM_1, &uart_config);

    uart_set_pin(UART_NUM_1, GPIO_NUM_36, GPIO_NUM_35, -1, -1);

    uart_driver_install(UART_NUM_1, 1024, 1024, 0, NULL, 0);
}