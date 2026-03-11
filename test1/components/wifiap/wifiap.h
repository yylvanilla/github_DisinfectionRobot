#ifndef WIFIAP_H
#define WIFIAP_H

// 宏定义加上 AP_ 前缀，避免和 wifista.h 冲突
#define AP_SSID "ESP32_Robot"
#define AP_PWD "12345678"

// 函数名也区分开来
void wifiap_init(void);

#endif // WIFIAP_H