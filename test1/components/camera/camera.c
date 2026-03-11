/*
 * @Author       : yyl
 * @Date         : 2026-02-28 22:59:04
 * @LastEditors  : yyl
 * @FilePath     : \test1\components\camera\camera.c
 * @LastEditTime : 2026-03-11 11:08:07
 * @Descripttion :
 * code bless us
 */
#include <stdio.h>
#include "camera.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_camera.h"

// static const char *TAG = "CAMERA";

// WROVER-KIT PIN Map
#define CAM_PIN_PWDN 48  // power down is not used
#define CAM_PIN_RESET 47 // software reset will be performed
#define CAM_PIN_XCLK GPIO_NUM_15
#define CAM_PIN_SIOD GPIO_NUM_4
#define CAM_PIN_SIOC GPIO_NUM_5

#define CAM_PIN_D7 GPIO_NUM_16
#define CAM_PIN_D6 GPIO_NUM_17
#define CAM_PIN_D5 GPIO_NUM_18
#define CAM_PIN_D4 GPIO_NUM_9
#define CAM_PIN_D3 GPIO_NUM_11
#define CAM_PIN_D2 GPIO_NUM_8
#define CAM_PIN_D1 GPIO_NUM_12
#define CAM_PIN_D0 GPIO_NUM_10
#define CAM_PIN_VSYNC GPIO_NUM_6
#define CAM_PIN_HREF GPIO_NUM_7
#define CAM_PIN_PCLK GPIO_NUM_13

static camera_config_t camera_config = {
    .pin_pwdn = CAM_PIN_PWDN,
    .pin_reset = CAM_PIN_RESET,
    .pin_xclk = CAM_PIN_XCLK,
    .pin_sccb_sda = CAM_PIN_SIOD,
    .pin_sccb_scl = CAM_PIN_SIOC,

    .pin_d7 = CAM_PIN_D7,
    .pin_d6 = CAM_PIN_D6,
    .pin_d5 = CAM_PIN_D5,
    .pin_d4 = CAM_PIN_D4,
    .pin_d3 = CAM_PIN_D3,
    .pin_d2 = CAM_PIN_D2,
    .pin_d1 = CAM_PIN_D1,
    .pin_d0 = CAM_PIN_D0,
    .pin_vsync = CAM_PIN_VSYNC,
    .pin_href = CAM_PIN_HREF,
    .pin_pclk = CAM_PIN_PCLK,

    .xclk_freq_hz = XCLK_FREQ_HZ,
    .ledc_timer = LEDC_TIMER_0,
    .ledc_channel = LEDC_CHANNEL_0,

    .pixel_format = PIXFORMAT_RGB565, // YUV422,GRAYSCALE,RGB565,JPEG
    .frame_size = FRAMESIZE_QVGA,     // QQVGA-UXGA, For ESP32, do not use sizes above QVGA when not JPEG. The performance of the ESP32-S series has improved a lot, but JPEG mode always gives better frame rates.

    .jpeg_quality = 12,                  // 0-63, for OV series camera sensors, lower number means higher quality
    .fb_count = 2,                       // When jpeg mode is used, if fb_count more than one, the driver will work in continuous mode.
    .grab_mode = CAMERA_GRAB_WHEN_EMPTY, // CAMERA_GRAB_LATEST. Sets when buffers should be filled
    .fb_location = CAMERA_FB_IN_PSRAM};  // CAMERA_FB_IN_PSRAM. Where the frame buffer should be located (PSRAM or DRAM)};

// esp_err_t camera_init()
// {
//     // power up the camera if PWDN pin is defined
//     if (CAM_PIN_PWDN != -1)
//     {
//         pinMode(CAM_PIN_PWDN, OUTPUT);
//         digitalWrite(CAM_PIN_PWDN, LOW);
//     }

//     // initialize the camera
//     esp_err_t err = esp_camera_init(&camera_config);
//     if (err != ESP_OK)
//     {
//         ESP_LOGE(TAG, "Camera Init Failed");
//         return err;
//     }

//     return ESP_OK;
// }
void camera_init(void)
{
    // power up the camera if PWDN pin is defined
    gpio_set_level(CAM_PIN_PWDN, 0);  // 取消低功耗模式，保持摄像头供电
    gpio_set_level(CAM_PIN_RESET, 0); // 复位摄像头
    vTaskDelay(20);
    gpio_set_level(CAM_PIN_RESET, 1);
    vTaskDelay(20);
    // initialize the camera
    esp_camera_init(&camera_config);
}
camera_fb_t *fb; // 因为要在主函数中使用，所以定义为全局变量
void camera_capture(void)
{
    // acquire a frame
    fb = esp_camera_fb_get(); // 采集图像数据存放到结构体指针里

    // replace this with your own function
    // process_image(fb->width, fb->height, fb->format, fb->buf, fb->len); // 将采集到的图像发送出去，这行代码以供修改

    // return the frame buffer back to the driver for reuse
    esp_camera_fb_return(fb); // 归还帧缓冲区给驱动程序
    fb = NULL;                // 避免悬空指针
}