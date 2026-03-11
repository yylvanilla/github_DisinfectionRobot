/*
 * @Author       : yyl
 * @Date         : 2026-02-27 13:23:25
 * @LastEditors  : yyl
 * @FilePath     : \test1\main\main.c
 * @LastEditTime : 2026-03-11 15:57:58
 * @Descripttion :
 * code bless us
 */
#include <stdio.h>
#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/uart.h"
#include "led.h"
#include "exti.h"
#include "timer.h"
#include "myuart.h"
#include "camera.h"
// #include "wifista.h" // 如果需要连外网路由器，放开这个注释并替换下面的wifiap
#include "wifiap.h" // 使用自建热点模式
#include "nvs_flash.h"

// Web 服务器和摄像头处理头文件
#include "esp_http_server.h"
#include "esp_camera.h"
#include "img_converters.h" // 用于 RGB565 转 JPEG

// ================= 传感器数据与串口任务 =================
// 全局变量，存放STM32发来的最新字符串
char global_sensor_data[256] = "等待 STM32 发送数据...";

void uart_receive_task(void *pvParameter)
{
    uint8_t rx_buf[256];
    while (1)
    {
        // 从 UART_NUM_1 读取数据，超时时间设为 100ms
        int rx_len = uart_read_bytes(UART_NUM_1, rx_buf, sizeof(rx_buf) - 1, 100 / portTICK_PERIOD_MS);
        if (rx_len > 0)
        {
            rx_buf[rx_len] = '\0'; // 加上字符串结束符
            // 将收到的数据复制给全局变量，供网页读取
            snprintf(global_sensor_data, sizeof(global_sensor_data), "%s", rx_buf);
        }
    }
}
// ==========================================================

// ================= HTTP 视频流与数据服务器 =================
#define PART_BOUNDARY "123456789000000000000987654321"
static const char *_STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char *_STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char *_STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

// 视频流处理接口
static esp_err_t stream_handler(httpd_req_t *req)
{
    camera_fb_t *fb = NULL;
    esp_err_t res = ESP_OK;
    char part_buf[64];

    res = httpd_resp_set_type(req, _STREAM_CONTENT_TYPE);
    if (res != ESP_OK)
        return res;

    while (true)
    {
        fb = esp_camera_fb_get();
        if (!fb)
        {
            printf("Camera capture failed\n");
            res = ESP_FAIL;
            break;
        }

        // 【软压缩逻辑：解决GC2145不支持JPEG的问题】
        uint8_t *jpg_buf = NULL;
        size_t jpg_len = 0;

        if (fb->format == PIXFORMAT_JPEG)
        {
            jpg_buf = fb->buf;
            jpg_len = fb->len;
        }
        else
        {
            // 使用 CPU 将 RGB565 压缩为 JPEG (80是画质，0-100)
            bool converted = frame2jpg(fb, 80, &jpg_buf, &jpg_len);
            if (!converted)
            {
                printf("JPEG compression failed\n");
                esp_camera_fb_return(fb);
                res = ESP_FAIL;
                break;
            }
        }

        res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        if (res == ESP_OK)
        {
            size_t hlen = snprintf(part_buf, 64, _STREAM_PART, jpg_len);
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK)
        {
            res = httpd_resp_send_chunk(req, (const char *)jpg_buf, jpg_len);
        }

        // 释放压缩产生的内存
        if (fb->format != PIXFORMAT_JPEG && jpg_buf != NULL)
        {
            free(jpg_buf);
        }

        esp_camera_fb_return(fb);
        if (res != ESP_OK)
        {
            break;
        }
    }
    return res;
}

// 传感器数据隐形接口
static esp_err_t data_handler(httpd_req_t *req)
{
    httpd_resp_set_type(req, "text/plain; charset=utf-8");
    return httpd_resp_send(req, global_sensor_data, strlen(global_sensor_data));
}

// 网页主界面接口 (加入手机适配与美化)
// 网页主界面接口 (分离 81 端口)
static esp_err_t index_handler(httpd_req_t *req)
{
    const char *html_page =
        "<!DOCTYPE html>"
        "<html><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0\">"
        "<title>ESP32 小车监控</title></head><body style=\"background-color:#f4f4f4; font-family: Arial, sans-serif;\">"
        "<h2 style=\"text-align:center; color:#333;\">畜禽舍监控中心</h2>"

        // --- 传感器数据显示区域 ---
        "<div style=\"text-align:center; font-size: 18px; margin-bottom: 15px; background:#fff; padding:15px; border-radius:8px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); width: 85%; margin: 10px auto;\">"
        "<span style=\"color:#888; font-size: 14px;\"> 实时数据：</span><br/>"
        "<span id=\"sensor_text\" style=\"color:#e74c3c; font-weight:bold; display:block; margin-top:10px;\">加载中...</span>"
        "</div>"

        // --- 视频流显示区域 ---
        "<div style=\"text-align:center;\">"
        // 注意：这里去掉了 src，改为下面用 JS 动态指向 81 端口
        "<img id=\"stream_img\" style=\"border:2px solid #ccc; border-radius:8px; max-width: 95%; box-shadow: 0 4px 8px rgba(0,0,0,0.2);\">"
        "</div>"

        // --- JavaScript 逻辑 ---
        "<script>"
        // 1. 动态设置视频流地址为 81 端口
        "document.getElementById('stream_img').src = 'http://' + window.location.hostname + ':81/stream';"
        // 2. 每秒获取一次数据
        "setInterval(function() {"
        "  fetch('/data').then(res => res.text()).then(text => {"
        "    document.getElementById('sensor_text').innerText = text;"
        "  }).catch(err => console.log('数据请求失败', err));"
        "}, 1000);"
        "</script>"

        "</body></html>";

    httpd_resp_set_type(req, "text/html; charset=utf-8");
    return httpd_resp_send(req, html_page, strlen(html_page));
}

// 启动服务器注册接口
// 启动双服务器注册接口
void start_camera_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;
    httpd_handle_t stream_server = NULL;

    // 1. 启动主服务器 (默认端口 80)，负责处理网页 UI 和传感器数据
    if (httpd_start(&server, &config) == ESP_OK)
    {
        httpd_uri_t uri_index = {.uri = "/", .method = HTTP_GET, .handler = index_handler, .user_ctx = NULL};
        httpd_register_uri_handler(server, &uri_index);

        httpd_uri_t uri_data = {.uri = "/data", .method = HTTP_GET, .handler = data_handler, .user_ctx = NULL};
        httpd_register_uri_handler(server, &uri_data);
    }

    // 2. 启动独立的流媒体服务器 (将端口改为 81)
    config.server_port = 81;
    config.ctrl_port = 32769; // 控制端口也要错开，否则会冲突报错
    if (httpd_start(&stream_server, &config) == ESP_OK)
    {
        httpd_uri_t uri_stream = {.uri = "/stream", .method = HTTP_GET, .handler = stream_handler, .user_ctx = NULL};
        httpd_register_uri_handler(stream_server, &uri_stream);
    }

    printf("-------> Web (Port 80) & Stream (Port 81) Servers Started! <-------\n");
}
// ==========================================================

void app_main(void)
{
    // 1. 硬件外设初始化
    led_init();
    exti_init();
    gptimer_init();
    uart_init();   // 初始化 UART1 (GPIO35(RX), GPIO36(TX))
    camera_init(); // 初始化 GC2145

    // 2. 稳健的 NVS 初始化 (WiFi 底层需要)
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 3. 启动 WiFi AP 模式 (ESP32变身路由器)
    wifiap_init();

    // 4. 等待一下网络准备
    vTaskDelay(2000 / portTICK_PERIOD_MS);

    // 5. 启动网页与视频流服务器
    start_camera_webserver();

    // 6. 启动串口接收数据的独立任务 (分配4096字节栈空间)
    xTaskCreatePinnedToCore(uart_receive_task, "uart_rx_task", 4096, NULL, 5, NULL, 0);

    // 7. 主循环防看门狗超时
    while (1)
    {
        vTaskDelay(100 / portTICK_PERIOD_MS);
    }
}