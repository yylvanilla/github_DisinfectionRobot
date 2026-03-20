#include "wifista.h"
#include "esp_wifi.h"
#include "driver/uart.h"
#include "myuart.h"
#include "stdio.h"
#include <string.h>

void wifista_event_handler(void *event_handler_arg, esp_event_base_t event_base, int32_t event_id, void *event_data)
{
    // 判断是哪个事件组
    if (event_base == WIFI_EVENT)
    {
        // 判断是哪个事件编号
        if (event_id == WIFI_EVENT_STA_START)
        {
            // 连接WiFi,产生联网事件WIFI_EVENT_STA_CONNECTED
            esp_wifi_connect();
        }
        else if (event_id == WIFI_EVENT_STA_CONNECTED)
        {
            // 直接用 printf 打印到终端！
            printf("-------> connected <-------\n");
        }
        else if (event_id == WIFI_EVENT_STA_DISCONNECTED)
        {
            printf("-------> disconnected <-------\n");
            esp_wifi_stop();
        }
    }
    if (event_base == IP_EVENT)
    {
        if (event_id == IP_EVENT_STA_GOT_IP)
        {
            ip_event_got_ip_t *event = (ip_event_got_ip_t *)event_data;
            // 直接用 printf 配合 ESP-IDF 提供的 IP 宏，一句话搞定！
            printf("-------> got ip: " IPSTR " <-------\n", IP2STR(&event->ip_info.ip));
        }
    }
}

void wifista_init(void)
{
    // 调用该函数初始化nvs
    esp_netif_init();
    // 初始化LWIP协议栈
    esp_event_loop_create_default();
    // 向循环事件组中注册要监听的时间组以及具体的事件编号，并创建与匹配对应的事件处理函数
    esp_event_handler_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifista_event_handler, NULL);
    // 第二个时间组（IP）
    esp_event_handler_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &wifista_event_handler, NULL);
    // 创建LWIP协议栈与STA模块的连接通道
    esp_netif_create_default_wifi_sta();
    // 初始化与wifi模块相关的底层硬件
    wifi_init_config_t wifi_cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_wifi_init(&wifi_cfg);
    // 将wifi工作模式设置为STA模式
    esp_wifi_set_mode(WIFI_MODE_STA);
    // 配置sta模式具体参数
    wifi_config_t wifista_cfg = {
        .sta = {
            .ssid = DEFAULT_SSID,
            .password = DEFAULT_PWD}};
    esp_wifi_set_config(WIFI_IF_STA, &wifista_cfg);
    // 启动wifi模块
    esp_wifi_start();
}