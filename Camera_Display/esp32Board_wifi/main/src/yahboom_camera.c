#include "yahboom_camera.h"  // 包含自定义的摄像头头文件
#include "my_usart.h"        // 包含自定义的串口通信头文件
#include "esp_log.h"         // 包含ESP-IDF的日志库
#include "esp_system.h"      // 包含ESP-IDF的系统相关API

static const char *TAG = "yahboom_camera";  // 定义日志标签，用于标识日志来源
static QueueHandle_t xQueueFrameO = NULL;   // 定义帧队列句柄，用于存储摄像头捕获的图像帧

// 图像处理任务函数
static void task_process_handler(void *arg)
{
    while (true)  // 无限循环，持续处理图像帧
    {
        camera_fb_t *frame = esp_camera_fb_get();  // 从摄像头获取一帧图像
        if (frame)  // 如果成功获取到图像帧
            xQueueSend(xQueueFrameO, &frame, portMAX_DELAY);  // 将图像帧发送到队列中
    }
}

// 摄像头注册和初始化函数
void my_register_camera(const pixformat_t pixel_fromat,  // 像素格式参数
                     const framesize_t frame_size,       // 帧大小参数
                     const uint8_t fb_count,             // 帧缓冲区数量
                     const QueueHandle_t frame_o)        // 帧队列句柄
{
    ESP_LOGI(TAG, "Camera module is %s", CAMERA_MODULE_NAME);  // 打印摄像头模块名称

// 条件编译：针对特定摄像头模块的GPIO配置
#if CONFIG_CAMERA_MODULE_ESP_EYE || CONFIG_CAMERA_MODULE_ESP32_CAM_BOARD
    /* IO13, IO14 默认设计为JTAG引脚，
     * 要将其用作通用输入引脚，
     * 首先将其声明为上拉输入 */
    gpio_config_t conf;              // 定义GPIO配置结构体
    conf.mode = GPIO_MODE_INPUT;     // 设置为输入模式
    conf.pull_up_en = GPIO_PULLUP_ENABLE;   // 启用上拉电阻
    conf.pull_down_en = GPIO_PULLDOWN_DISABLE; // 禁用下拉电阻
    conf.intr_type = GPIO_INTR_DISABLE;     // 禁用中断
    conf.pin_bit_mask = 1LL << 13;          // 配置IO13
    gpio_config(&conf);                     // 应用GPIO配置
    conf.pin_bit_mask = 1LL << 14;          // 配置IO14
    gpio_config(&conf);                     // 应用GPIO配置
#endif

    camera_config_t config;                 // 定义摄像头配置结构体
    config.ledc_channel = LEDC_CHANNEL_0;   // 设置LEDC通道
    config.ledc_timer = LEDC_TIMER_0;       // 设置LEDC定时器
    config.pin_d0 = CAMERA_PIN_D0;          // 配置数据线D0引脚
    config.pin_d1 = CAMERA_PIN_D1;          // 配置数据线D1引脚
    config.pin_d2 = CAMERA_PIN_D2;          // 配置数据线D2引脚
    config.pin_d3 = CAMERA_PIN_D3;          // 配置数据线D3引脚
    config.pin_d4 = CAMERA_PIN_D4;          // 配置数据线D4引脚
    config.pin_d5 = CAMERA_PIN_D5;          // 配置数据线D5引脚
    config.pin_d6 = CAMERA_PIN_D6;          // 配置数据线D6引脚
    config.pin_d7 = CAMERA_PIN_D7;          // 配置数据线D7引脚
    config.pin_xclk = CAMERA_PIN_XCLK;      // 配置XCLK时钟引脚
    config.pin_pclk = CAMERA_PIN_PCLK;      // 配置PCLK像素时钟引脚
    config.pin_vsync = CAMERA_PIN_VSYNC;    // 配置VSYNC垂直同步引脚
    config.pin_href = CAMERA_PIN_HREF;      // 配置HREF水平参考引脚
    config.pin_sscb_sda = CAMERA_PIN_SIOD;  // 配置SCCB数据线SDA引脚
    config.pin_sscb_scl = CAMERA_PIN_SIOC;  // 配置SCCB时钟线SCL引脚
    config.pin_pwdn = CAMERA_PIN_PWDN;      // 配置电源关闭引脚
    config.pin_reset = CAMERA_PIN_RESET;    // 配置复位引脚
    config.xclk_freq_hz = XCLK_FREQ_HZ;     // 设置XCLK频率
    config.pixel_format = pixel_fromat;     // 设置像素格式
    config.frame_size = frame_size;         // 设置帧大小
    config.jpeg_quality = 12;               // 设置JPEG质量（数值越小质量越高）
    config.fb_count = fb_count;             // 设置帧缓冲区数量
    config.fb_location = CAMERA_FB_IN_PSRAM;// 设置帧缓冲区位置在PSRAM中
    config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;// 设置抓取模式为空时抓取

    // 初始化摄像头
    esp_err_t err = esp_camera_init(&config);  // 调用ESP-IDF摄像头初始化函数
    if (err != ESP_OK)  // 如果初始化失败
    {
        ESP_LOGE(TAG, "Camera init failed with error 0x%x", err);  // 打印错误日志
        return;  // 返回，不继续执行
    }

    sensor_t *s = esp_camera_sensor_get();  // 获取摄像头传感器句柄
    // 根据不同传感器PID进行特定配置
    if (s->id.PID == OV3660_PID || s->id.PID == OV2640_PID) {
        s->set_vflip(s, 1); // 垂直翻转图像
    } else if (s->id.PID == GC0308_PID) {
        s->set_hmirror(s, 0);  // 关闭水平镜像
    } else if (s->id.PID == GC032A_PID) {
        s->set_vflip(s, 1);    // 垂直翻转图像
    }

    // 针对OV3660传感器的额外配置
    if (s->id.PID == OV3660_PID)
    {
        s->set_brightness(s, 1);  // 稍微提高亮度
        s->set_saturation(s, -2); // 降低饱和度
    }

    // 针对GC2145传感器的特殊配置
    if(s->id.PID == GC2145_PID)
    {
        // 关闭白平衡
        s->set_reg(s, 0xfe, 0xFF, 0);    // 设置寄存器地址0xfe的值为0
        s->set_reg(s, 0x42, 0xFF, 0xfd); // 设置寄存器地址0x42的值为0xfd
    }

    xQueueFrameO = frame_o;  // 保存传入的帧队列句柄
    // 创建图像处理任务并绑定到核心1
    xTaskCreatePinnedToCore(task_process_handler, TAG, 3 * 1024, NULL, 5, NULL, 1);
}