/*
 * @Author       : yyl
 * @Date         : 2026-02-27 13:23:25
 * @LastEditors  : yyl
 * @FilePath     : \test1\main\main.c
 * @LastEditTime : 2026-03-11 14:08:30
 * @Descripttion :
 * code bless us
 */
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "led.h"
#include "exti.h"
#include "timer.h"
#include "myuart.h"
#include "driver/uart.h"
#include "camera.h"
#include "wifista.h"
#include "nvs_flash.h"
#include "esp_http_server.h"
#include "esp_camera.h"
#include "img_converters.h"
#include "wifiap.h"

// ================= HTTP 视频流服务器代码 =================
#define PART_BOUNDARY "123456789000000000000987654321"
static const char *_STREAM_CONTENT_TYPE = "multipart/x-mixed-replace;boundary=" PART_BOUNDARY;
static const char *_STREAM_BOUNDARY = "\r\n--" PART_BOUNDARY "\r\n";
static const char *_STREAM_PART = "Content-Type: image/jpeg\r\nContent-Length: %u\r\n\r\n";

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

        // ============ 【新增的软压缩逻辑】 ============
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
        // ============================================

        res = httpd_resp_send_chunk(req, _STREAM_BOUNDARY, strlen(_STREAM_BOUNDARY));
        if (res == ESP_OK)
        {
            // 注意这里发送的长度变成了压缩后的 jpg_len
            size_t hlen = snprintf(part_buf, 64, _STREAM_PART, jpg_len);
            res = httpd_resp_send_chunk(req, part_buf, hlen);
        }
        if (res == ESP_OK)
        {
            // 发送压缩后的图像数据 jpg_buf
            res = httpd_resp_send_chunk(req, (const char *)jpg_buf, jpg_len);
        }

        // 如果我们调用 frame2jpg 申请了新内存，用完一定要释放，否则会内存泄漏！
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

static esp_err_t index_handler(httpd_req_t *req)
{
    const char *html_page =
        "<html><body>"
        "<h1 style=\"text-align:center;\">ESP32-S3 Camera Stream</h1>"
        "<div style=\"text-align:center;\"><img src=\"/stream\" style=\"border:2px solid black; max-width: 100%;\"></div>"
        "</body></html>";
    httpd_resp_set_type(req, "text/html");
    return httpd_resp_send(req, html_page, strlen(html_page));
}

void start_camera_webserver(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    httpd_handle_t server = NULL;

    if (httpd_start(&server, &config) == ESP_OK)
    {
        httpd_uri_t uri_index = {
            .uri = "/",
            .method = HTTP_GET,
            .handler = index_handler,
            .user_ctx = NULL};
        httpd_register_uri_handler(server, &uri_index);

        httpd_uri_t uri_stream = {
            .uri = "/stream",
            .method = HTTP_GET,
            .handler = stream_handler,
            .user_ctx = NULL};
        httpd_register_uri_handler(server, &uri_stream);

        printf("-------> Video Stream Server Started! <-------\n");
    }
}
// ==========================================================
void gpio_toggle(gpio_num_t gpio_num)
{
    int level = gpio_get_level(gpio_num);
    gpio_set_level(gpio_num, !level);
}

void led_task(void *pvParameter)
{
    while (1)
    {
        // gpio_set_level(GPIO_NUM_40, 1);
        // vTaskDelay(500);
        // gpio_set_level(GPIO_NUM_40, 0);
        // vTaskDelay(500);
        vTaskDelay(5);
    }
}
void uart_task(void *pvParameter)
{
    while (1)
    {
        printf("UART Task Running...\n");
        vTaskDelay(1000);
    }
}

void app_main(void)
{
    led_init();
    exti_init();
    gptimer_init();
    uart_init();
    camera_init();
    nvs_flash_init();
    // wifista_init();
    wifiap_init();
    // 【新增】等待WiFi连接几秒钟，然后启动网页服务器
    vTaskDelay(3000 / portTICK_PERIOD_MS);
    start_camera_webserver();

    // uint8_t uart_receive[1024] = {0}; // 使用 {0} 初始化数组
    // int uart_len = 0;
    // xTaskCreatePinnedToCore(led_task, "LED Task", 2048, NULL, 5, NULL, 0);
    // xTaskCreatePinnedToCore(uart_task, "UART Task", 2048, NULL, 5, NULL, 0);
    while (1)
    {
        // if (flag_500ms == 1)
        // {
        //     flag_500ms = 0;
        //     gpio_toggle(GPIO_NUM_40);
        //     printf("Timer Alarm Triggered!\n");
        //     /* code */
        // }

        // uart_len = uart_read_bytes(UART_NUM_1, uart_receive, 1024, 100);
        // if (uart_len > 0)
        // {
        //     uart_write_bytes(UART_NUM_1, uart_receive, uart_len);
        //     uart_flush(UART_NUM_1);
        //     /* code */
        // }

        /* code */
        vTaskDelay(10); // 添加延时，防止看门狗超时
    }
}
