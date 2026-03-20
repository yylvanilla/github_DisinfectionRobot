/*
 * @Author       : yyl
 * @Date         : 2026-02-27 13:23:25
 * @LastEditors  : yyl
 * @FilePath     : \test1\main\main.c
 * @LastEditTime : 2026-03-11 20:45:54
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
// ================= 新增：单次拍照接口 (专供微信小程序) =================
static esp_err_t capture_handler(httpd_req_t *req)
{
    camera_fb_t *fb = esp_camera_fb_get();
    if (!fb)
    {
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }

    uint8_t *jpg_buf = NULL;
    size_t jpg_len = 0;

    // 软压缩逻辑 (与视频流一样)
    if (fb->format == PIXFORMAT_JPEG)
    {
        jpg_buf = fb->buf;
        jpg_len = fb->len;
    }
    else
    {
        bool converted = frame2jpg(fb, 80, &jpg_buf, &jpg_len);
        if (!converted)
        {
            esp_camera_fb_return(fb);
            httpd_resp_send_500(req);
            return ESP_FAIL;
        }
    }

    // 设置响应头，防止浏览器和小程序缓存旧图片
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store, no-cache, must-revalidate, max-age=0");
    httpd_resp_set_hdr(req, "Pragma", "no-cache");

    // 发送这张照片
    esp_err_t res = httpd_resp_send(req, (const char *)jpg_buf, jpg_len);

    if (fb->format != PIXFORMAT_JPEG && jpg_buf != NULL)
    {
        free(jpg_buf);
    }
    esp_camera_fb_return(fb);
    return res;
}
// ==========================================================

// 网页主界面接口 (加入手机适配与美化)
// 网页主界面接口 (分离 81 端口)

// ================= 新增：网页控制指令接收接口 =================
static esp_err_t action_handler(httpd_req_t *req)
{
    char buf[100];
    char cmd[16] = {0};

    // 获取 URL 中的参数 (例如 /action?cmd=F)
    if (httpd_req_get_url_query_len(req) > 0)
    {
        if (httpd_req_get_url_query_str(req, buf, sizeof(buf)) == ESP_OK)
        {
            if (httpd_query_key_value(buf, "cmd", cmd, sizeof(cmd)) == ESP_OK)
            {

                // 拼接你要发给 STM32 的指令。为了 STM32 好解析，建议加上包头$和包尾#
                char uart_cmd[32];
                snprintf(uart_cmd, sizeof(uart_cmd), "$%s#", cmd);

                // 通过 UART1 发送给 STM32
                uart_write_bytes(UART_NUM_1, uart_cmd, strlen(uart_cmd));
                printf("已发送控制指令给 STM32: %s\n", uart_cmd);
            }
        }
    }

    // 返回成功状态给浏览器，让它知道发成功了
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    return httpd_resp_send(req, "OK", 2);
}
// ==========================================================
// 网页主界面接口 (加入方向控制面板)
static esp_err_t index_handler(httpd_req_t *req)
{
    const char *html_page =
        "<!DOCTYPE html>"
        "<html><head><meta charset=\"utf-8\">"
        "<meta name=\"viewport\" content=\"width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no\">"
        "<title>ESP32 小车监控</title></head><body style=\"background-color:#f4f4f4; font-family: Arial, sans-serif; margin:0; padding:10px;\">"
        "<h3 style=\"text-align:center; color:#333; margin-top:5px;\">智能消毒小车监控中心</h3>"

        // --- 视频流显示区域 ---
        "<div style=\"text-align:center;\">"
        "<img id=\"stream_img\" style=\"border:2px solid #ccc; border-radius:8px; width: 100%; max-width: 400px; box-shadow: 0 4px 8px rgba(0,0,0,0.2);\">"
        "</div>"

        // --- 传感器数据显示区域 ---
        "<div style=\"text-align:center; font-size: 16px; background:#fff; padding:10px; border-radius:8px; box-shadow: 0 2px 4px rgba(0,0,0,0.1); max-width: 380px; margin: 10px auto;\">"
        "<span style=\"color:#888; font-size: 12px;\">STM32 实时数据：</span><br/>"
        "<span id=\"sensor_text\" style=\"color:#e74c3c; font-weight:bold; display:block; margin-top:5px;\">加载中...</span>"
        "</div>"

        // --- 遥控器按键区域 ---
        "<div style=\"text-align:center; margin-top:15px; user-select:none;\">"
        "  <button onmousedown=\"sendCmd('F')\" onmouseup=\"sendCmd('S')\" ontouchstart=\"sendCmd('F')\" ontouchend=\"sendCmd('S')\" style=\"width:80px; height:50px; font-size:16px; font-weight:bold; margin:5px; border-radius:8px; background:#3498db; color:#fff; border:none;\">前进</button><br>"
        "  <button onmousedown=\"sendCmd('L')\" onmouseup=\"sendCmd('S')\" ontouchstart=\"sendCmd('L')\" ontouchend=\"sendCmd('S')\" style=\"width:80px; height:50px; font-size:16px; font-weight:bold; margin:5px; border-radius:8px; background:#3498db; color:#fff; border:none;\">左转</button>"
        "  <button onmousedown=\"sendCmd('B')\" onmouseup=\"sendCmd('S')\" ontouchstart=\"sendCmd('B')\" ontouchend=\"sendCmd('S')\" style=\"width:80px; height:50px; font-size:16px; font-weight:bold; margin:5px; border-radius:8px; background:#3498db; color:#fff; border:none;\">后退</button>"
        "  <button onmousedown=\"sendCmd('R')\" onmouseup=\"sendCmd('S')\" ontouchstart=\"sendCmd('R')\" ontouchend=\"sendCmd('S')\" style=\"width:80px; height:50px; font-size:16px; font-weight:bold; margin:5px; border-radius:8px; background:#3498db; color:#fff; border:none;\">右转</button>"
        "</div>"

        // --- JavaScript 逻辑 ---
        "<script>"
        // 指令发送函数
        "function sendCmd(cmd) { fetch('/action?cmd=' + cmd); }"
        // 视频流绑定
        "document.getElementById('stream_img').src = 'http://' + window.location.hostname + ':81/stream';"
        // 数据刷新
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
        // 挂载控制接口
        httpd_uri_t uri_action = {.uri = "/action", .method = HTTP_GET, .handler = action_handler, .user_ctx = NULL};
        httpd_register_uri_handler(server, &uri_action);
        // 在主服务器 (端口 80) 的 if (httpd_start(&server, &config) == ESP_OK) 里面添加：
        httpd_uri_t uri_capture = {.uri = "/capture", .method = HTTP_GET, .handler = capture_handler, .user_ctx = NULL};
        httpd_register_uri_handler(server, &uri_capture);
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