/*
 * @Author       : yyl
 * @Date         : 2026-03-11 13:54:15
 * @LastEditors  : yyl
 * @FilePath     : \test1\components\wifiap\wifiap.h
 * @LastEditTime : 2026-03-17 22:31:44
 * @Descripttion :   
 * code bless us
 */
#ifndef WIFIAP_H
#define WIFIAP_H

// 宏定义加上 AP_ 前缀，避免和 wifista.h 冲突
#define AP_SSID "ESP32_Robot"
#define AP_PWD "12345678"

// 函数名也区分开来
void wifiap_init(void);

#endif // WIFIAP_H